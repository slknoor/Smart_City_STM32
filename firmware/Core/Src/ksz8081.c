/**
  ******************************************************************************
  * @file    ksz8081.c
  * @brief   Microchip KSZ8081 (RMII) Ethernet PHY surucusu - STM32F4 + LwIP
  ******************************************************************************
  */
#include "ksz8081.h"
#if !NO_SYS
#include "lwip/tcpip.h"      /* LOCK_TCPIP_CORE / UNLOCK_TCPIP_CORE */
#include "cmsis_os.h"
#endif

/* ---------------- Ozel degiskenler ---------------- */
static int      phy_addr = -1;   /* bulunan PHY adresi            */
static int      phy_link = 0;    /* 1 = kablo baglantisi var       */
static uint32_t phy_mode = 0;    /* PHY Control 1, bit[2:0]        */

/* ---------------- MDIO (dusuk seviye) ----------------
   STM32'nin MDIO register'larina (MACMIIAR / MACMIIDR) dogrudan erisir.
   MDIO, REF_CLK'ye ihtiyac duymaz; bu yuzden HAL_ETH_Init()'ten once de calisir. */

#define MDIO_TIMEOUT   100000U

static void mdio_wait_idle(void)
{
  uint32_t n = MDIO_TIMEOUT;
  while ((ETH->MACMIIAR & ETH_MACMIIAR_MB) && --n) { }
}

static uint16_t mdio_read(uint32_t phy, uint32_t reg)
{
  mdio_wait_idle();                                       /* bus bos mu? */
  ETH->MACMIIAR = (ETH->MACMIIAR & ETH_MACMIIAR_CR)      /* MDC bolucusu korunur */
                | ((phy << 11) & ETH_MACMIIAR_PA)         /* PHY adresi           */
                | ((reg << 6)  & ETH_MACMIIAR_MR)         /* register adresi      */
                | ETH_MACMIIAR_MB;                        /* okuma baslat         */

  uint32_t n = MDIO_TIMEOUT;
  while ((ETH->MACMIIAR & ETH_MACMIIAR_MB) && --n) { }

  return (uint16_t)(ETH->MACMIIDR & 0xFFFFU);
}

static void mdio_write(uint32_t phy, uint32_t reg, uint16_t value)
{
  mdio_wait_idle();                                       /* bus bos mu? */
  ETH->MACMIIDR = value;
  ETH->MACMIIAR = (ETH->MACMIIAR & ETH_MACMIIAR_CR)
                | ((phy << 11) & ETH_MACMIIAR_PA)
                | ((reg << 6)  & ETH_MACMIIAR_MR)
                | ETH_MACMIIAR_MW                         /* yazma               */
                | ETH_MACMIIAR_MB;                        /* baslat              */

  uint32_t n = MDIO_TIMEOUT;
  while ((ETH->MACMIIAR & ETH_MACMIIAR_MB) && --n) { }
}

/* ---------------- Dis fonksiyonlar ---------------- */

uint16_t KSZ8081_ReadReg(uint32_t reg)
{
  if (phy_addr < 0) return 0xFFFFU;
  return mdio_read((uint32_t)phy_addr, reg);
}

void KSZ8081_WriteReg(uint32_t reg, uint16_t value)
{
  if (phy_addr < 0) return;
  mdio_write((uint32_t)phy_addr, reg, value);
}

int KSZ8081_PreInit(void)
{
  /* MDC saati: HCLK/102 (HCLK 150-168 MHz icin dogru aralik) */
  ETH->MACMIIAR = (ETH->MACMIIAR & ~ETH_MACMIIAR_CR) | ETH_MACMIIAR_CR_Div102;

  /* 1) PHY'i bul: ID register'i 0x0022 olan adres */
  phy_addr = -1;
  for (uint32_t a = 0; a < 32U; a++) {
    if (mdio_read(a, KSZ8081_REG_PHYID1) == KSZ8081_PHYID1_VALUE) {
      phy_addr = (int)a;
      break;
    }
  }
  if (phy_addr < 0) {
    return -1;                                   /* PHY cevap vermiyor */
  }

  /* 2) RMII saat modunu ayarla (register 0x1F, bit 7) */
  uint16_t ctrl2 = KSZ8081_ReadReg(KSZ8081_REG_PHYCTRL2);
#if KSZ8081_RMII_CLK_BIT7
  ctrl2 |=  (uint16_t)KSZ8081_CTRL2_RMII_CLK;
#else
  ctrl2 &= (uint16_t)~KSZ8081_CTRL2_RMII_CLK;
#endif
  KSZ8081_WriteReg(KSZ8081_REG_PHYCTRL2, ctrl2);

  /* 3) PHY'in REF_CLK cikisi otursun (RTOS'ta HAL_Delay TIM6 ile calisir) */
  HAL_Delay(50);

  return phy_addr;
}

void KSZ8081_LinkProcess(ETH_HandleTypeDef *heth, struct netif *netif)
{
  if (phy_addr < 0) return;

  /* Link biti "latching low": ilk okuma eski degeri verebilir, ikincisi guncel */
  (void)KSZ8081_ReadReg(KSZ8081_REG_BMSR);
  uint16_t bmsr = KSZ8081_ReadReg(KSZ8081_REG_BMSR);
  phy_link = (bmsr & KSZ8081_BMSR_LINK_UP) ? 1 : 0;

  if (phy_link && !netif_is_link_up(netif)) {
    /* Link yeni geldi: PHY'in anlastigi hiz/duplex'i oku */
    phy_mode = KSZ8081_ReadReg(KSZ8081_REG_PHYCTRL1) & KSZ8081_MODE_MASK;

    uint32_t speed, duplex;
    switch (phy_mode) {
      case KSZ8081_MODE_10_HALF:  speed = ETH_SPEED_10M;  duplex = ETH_HALFDUPLEX_MODE; break;
      case KSZ8081_MODE_100_HALF: speed = ETH_SPEED_100M; duplex = ETH_HALFDUPLEX_MODE; break;
      case KSZ8081_MODE_10_FULL:  speed = ETH_SPEED_10M;  duplex = ETH_FULLDUPLEX_MODE; break;
      case KSZ8081_MODE_100_FULL: speed = ETH_SPEED_100M; duplex = ETH_FULLDUPLEX_MODE; break;
      default: return;                           /* auto-negotiation henuz bitmedi */
    }

    /* MAC'i ayni hiz/duplex'e ayarla ve Ethernet'i baslat */
    ETH_MACConfigTypeDef mac = {0};
    HAL_ETH_GetMACConfig(heth, &mac);
    mac.Speed      = speed;
    mac.DuplexMode = duplex;
    HAL_ETH_SetMACConfig(heth, &mac);
#if NO_SYS
    HAL_ETH_Start(heth);          /* RTOS'suz: paketler polling ile okunur */
#else
    HAL_ETH_Start_IT(heth);       /* RTOS: paket gelince kesme -> ethernetif_input task'i */
    LOCK_TCPIP_CORE();            /* LwIP'ye baska task'tan dokunurken kilit sart */
#endif
    netif_set_up(netif);
    netif_set_link_up(netif);
#if !NO_SYS
    UNLOCK_TCPIP_CORE();
#endif
  }
  else if (!phy_link && netif_is_link_up(netif)) {
    /* Link gitti: Ethernet'i durdur */
#if NO_SYS
    HAL_ETH_Stop(heth);
#else
    HAL_ETH_Stop_IT(heth);
    LOCK_TCPIP_CORE();
#endif
    netif_set_down(netif);
    netif_set_link_down(netif);
#if !NO_SYS
    UNLOCK_TCPIP_CORE();
#endif
  }
}

int KSZ8081_GetAddress(void)  { return phy_addr; }
int KSZ8081_IsLinkUp(void)    { return phy_link; }
uint32_t KSZ8081_GetMode(void){ return phy_mode; }
