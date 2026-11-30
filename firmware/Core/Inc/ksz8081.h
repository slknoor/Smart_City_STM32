/**
  ******************************************************************************
  * @file    ksz8081.h
  * @brief   Microchip KSZ8081 (RMII) Ethernet PHY surucusu - STM32F4 + LwIP
  *
  * Bu surucu iki is yapar:
  *  1) KSZ8081_PreInit():  HAL_ETH_Init() calismadan ONCE PHY'i bulur ve
  *                         RMII saat modunu (register 0x1F, bit 7) ayarlar.
  *                         Bu yapilmazsa PHY 50 MHz REF_CLK uretmez ve
  *                         HAL_ETH_Init() hata verir.
  *  2) KSZ8081_LinkProcess(): Kablo baglantisini izler; link gelince MAC'i
  *                         PHY'in anlastigi hiz/duplex'e ayarlayip Ethernet'i
  *                         baslatir, link gidince durdurur.
  *
  * Kullanim:
  *  - ethernetif.c, USER CODE BEGIN ETH_MspInit 1  ->  KSZ8081_PreInit();
  *  - main.c ana dongusu (or. 200 ms'de bir)       ->  KSZ8081_LinkProcess(&heth, &gnetif);
  ******************************************************************************
  */
#ifndef KSZ8081_H
#define KSZ8081_H

#include "stm32f4xx_hal.h"
#include "lwip/netif.h"

/* ---------------- Kart ayari ---------------- */
/* RMII saat modu biti (register 0x1F, bit 7).
   Bu kartta calisan degeri buraya yaz: 1 veya 0. */
#ifndef KSZ8081_RMII_CLK_BIT7
#define KSZ8081_RMII_CLK_BIT7     1
#endif

/* ---------------- KSZ8081 register'lari ---------------- */
#define KSZ8081_REG_BMCR          0x00U   /* Basic Control                 */
#define KSZ8081_REG_BMSR          0x01U   /* Basic Status                  */
#define KSZ8081_REG_PHYID1        0x02U   /* PHY Identifier 1              */
#define KSZ8081_REG_PHYID2        0x03U   /* PHY Identifier 2              */
#define KSZ8081_REG_PHYCTRL1      0x1EU   /* PHY Control 1 (hiz/duplex)    */
#define KSZ8081_REG_PHYCTRL2      0x1FU   /* PHY Control 2 (RMII clock mode) */

#define KSZ8081_PHYID1_VALUE      0x0022U /* Micrel/Microchip identify    */
#define KSZ8081_BMSR_LINK_UP      (1U << 2)
#define KSZ8081_CTRL2_RMII_CLK    (1U << 7)

/* PHY Control 1, bit[2:0]: */
#define KSZ8081_MODE_MASK         0x7U
#define KSZ8081_MODE_10_HALF      0x1U
#define KSZ8081_MODE_100_HALF     0x2U
#define KSZ8081_MODE_10_FULL      0x5U
#define KSZ8081_MODE_100_FULL     0x6U

/* ---------------- functions ---------------- */
int      KSZ8081_PreInit(void);

void     KSZ8081_LinkProcess(ETH_HandleTypeDef *heth, struct netif *netif);

int      KSZ8081_GetAddress(void);   /* -1 = bulunamadi */
int      KSZ8081_IsLinkUp(void);     /* 1 = kablo baglantisi var */
uint32_t KSZ8081_GetMode(void);      /* son okunan hiz/duplex modu */

uint16_t KSZ8081_ReadReg(uint32_t reg);
void     KSZ8081_WriteReg(uint32_t reg, uint16_t value);

#endif /* KSZ8081_H */
