# simulate_gps.ps1
# PC GPS simulator: publishes a looped route through Gothenburg every 2 s.
# Lets you test the map without the STM32 board or any GPS hardware.
#
# Usage (PowerShell):
#   .\tools\simulate_gps.ps1                       # broker 192.168.137.1
#   .\tools\simulate_gps.ps1 -Broker localhost     # other broker address
# Stop with Ctrl+C.
#
# If scripts are blocked, run once:  Set-ExecutionPolicy -Scope CurrentUser RemoteSigned

param(
  [string]$Broker = "192.168.137.1",
  [int]$IntervalSeconds = 2
)

$pub   = "C:\Program Files\mosquitto\mosquitto_pub.exe"
$topic = "smartcity/objects/car-001/location"

# Same route as firmware/Core/Src/fake_gps.c (latitude, longitude)
$route = @(
  @("57.697000", "11.979000"),  # Gotaplatsen
  @("57.699000", "11.977000"),  # Avenyn
  @("57.701500", "11.974500"),  # Avenyn
  @("57.704000", "11.970000"),  # Kungsportsplatsen
  @("57.706800", "11.968000"),  # Brunnsparken
  @("57.708000", "11.969000"),  # Nordstan
  @("57.709000", "11.973000"),  # Centralstationen
  @("57.713000", "11.967000")   # Lilla Bommen
)

if (-not (Test-Path $pub)) {
  Write-Error "mosquitto_pub.exe not found at $pub. Install Mosquitto or fix the path."
  exit 1
}

Write-Host "Publishing to $topic on $Broker every $IntervalSeconds s (Ctrl+C to stop)"
while ($true) {
  foreach ($p in $route) {
    # \" = a literal quote for mosquitto_pub (Windows PowerShell 5.1 argument quirk)
    $json = '{\"id\":\"car-001\",\"type\":\"vehicle\",\"name\":\"Hitachi Test Car\",\"latitude\":' + $p[0] + ',\"longitude\":' + $p[1] + '}'
    & $pub -h $Broker -t $topic -m $json
    Write-Host ("sent  lat={0}  lon={1}" -f $p[0], $p[1])
    Start-Sleep -Seconds $IntervalSeconds
  }
}
