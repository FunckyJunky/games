# findport.ps1: prints the COM port of the one Espressif USB device plugged in (VID 303A: ESP32-C3/S3 native USB),
# or NONE, or MANY COMx COMy.
$ports = @(Get-CimInstance Win32_PnPEntity | Where-Object { $_.PNPDeviceID -match 'VID_303A' -and $_.Name -match '\(COM\d+\)' } |
  ForEach-Object { [regex]::Match($_.Name, 'COM\d+').Value })
if ($ports.Count -eq 1) { $ports[0] } elseif ($ports.Count -gt 1) { 'MANY ' + ($ports -join ' ') } else { 'NONE' }
