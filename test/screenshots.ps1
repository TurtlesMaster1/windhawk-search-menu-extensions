# Types each query into the real search box (through UI Automation) and saves a picture of the search
# window to out\shots. Don't run it while someone is using the PC. Look through the pictures before
# publishing any: Windows mixes in this PC's own apps and files.
#   test\screenshots.ps1 -queries @{ weather = 'weather paris'; calculator = '12*7.5' }
param([System.Collections.IDictionary]$queries, [int]$wait = 3500)
Add-Type -AssemblyName UIAutomationClient,UIAutomationTypes,System.Drawing
Add-Type 'using System;using System.Runtime.InteropServices;public class Dpi{[DllImport("user32.dll")]public static extern bool SetProcessDPIAware();}'
[void][Dpi]::SetProcessDPIAware()
$A=[System.Windows.Automation.AutomationElement]; $TS=[System.Windows.Automation.TreeScope]
function Find($parent,$scope,$prop,$value){ $parent.FindFirst($scope,(New-Object System.Windows.Automation.PropertyCondition($prop,$value))) }
function Composer { Find $A::RootElement $TS::Children $A::ClassNameProperty 'ShellUXFrameWindowClass' }
$out = Join-Path $PSScriptRoot '..\out\shots'
New-Item -ItemType Directory -Force $out | Out-Null
foreach ($name in $queries.Keys) {
  $comp = Composer
  if (-not $comp) {
    $btn = Find (Find $A::RootElement $TS::Children $A::ClassNameProperty 'Shell_TrayWnd') $TS::Descendants $A::AutomationIdProperty 'ComposerControlTaskbarUx'
    $o = $null
    if ($btn.TryGetCurrentPattern([System.Windows.Automation.InvokePattern]::Pattern,[ref]$o)) { $o.Invoke() } else { $btn.GetCurrentPattern([System.Windows.Automation.TogglePattern]::Pattern).Toggle() }
    for ($i=0; $i -lt 40 -and -not $comp; $i++) { Start-Sleep -Milliseconds 100; $comp = Composer }
    if (-not $comp) { "$($name): search did not open"; continue }
  }
  $edit = Find $comp $TS::Descendants $A::AutomationIdProperty 'Entry'
  $edit.GetCurrentPattern([System.Windows.Automation.ValuePattern]::Pattern).SetValue($queries[$name])
  Start-Sleep -Milliseconds $wait
  $comp = Composer
  if (-not $comp) { "$($name): search closed"; continue }
  "== $name"
  $item = New-Object System.Windows.Automation.PropertyCondition($A::ControlTypeProperty,[System.Windows.Automation.ControlType]::ListItem)
  $rows = @($comp.FindAll($TS::Descendants,$item))
  $rows | % { "  $($_.Current.Name)" }
  # The window covers the whole screen: keep the part with the box and the rows.
  $r = (Find $comp $TS::Descendants $A::AutomationIdProperty 'Entry').Current.BoundingRectangle
  foreach ($row in $rows) { if ($row.Current.BoundingRectangle.Width -gt 0) { $r.Union($row.Current.BoundingRectangle) } }
  "  bounds $r"
  $r.Inflate(24, 60)
  $r.Intersect($comp.Current.BoundingRectangle)
  $bmp = New-Object System.Drawing.Bitmap ([int]$r.Width),([int]$r.Height)
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.CopyFromScreen([int]$r.X,[int]$r.Y,0,0,$bmp.Size)
  $bmp.Save((Join-Path $out "$name.png"))
  $g.Dispose(); $bmp.Dispose()
}
