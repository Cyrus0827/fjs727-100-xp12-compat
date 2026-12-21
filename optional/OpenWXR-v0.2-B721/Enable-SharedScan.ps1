# Run with X-Plane closed. Pass the aircraft directory, not the simulator root.
[CmdletBinding(SupportsShouldProcess)]
param([Parameter(Mandatory=$true)][string]$Aircraft)
$ErrorActionPreference='Stop'
$base=(Resolve-Path -LiteralPath $Aircraft).ProviderPath
if ((Split-Path -Leaf $base) -cne '_FJS_727_Series_Pro_100_V3.31') {
    throw 'This configuration is specific to _FJS_727_Series_Pro_100_V3.31.'
}
$radar=Join-Path $base 'plugins\OpenWXR'
$cfg=Join-Path $radar 'OpenWXR.cfg'
$hash=(Get-FileHash -LiteralPath $cfg).Hash
$target='BFF6B2EE5CC0E9DB4A3EE7905A77FDA9DE9171EB4D3C05895ABF69F55FA568D1'
if ($hash -notin @('816C26411F85E93EA86FF80850375E28C2AB17B4685EA581748D26F53387449E',
                   '32F69B0B3289D72C7A53E4AC1FCA3F524B24423506B8ADD4B2588D568ABF581E',$target)){
    throw 'Unrecognized OpenWXR.cfg. No changes made.'
}
$compat=Join-Path $base 'plugins\B721Weather\win_x64\B721Weather.xpl'
if ((Get-FileHash -LiteralPath $compat).Hash -ne '6E4D36D74A7F75F46A3BDE45B9018986DD5290092DB86EA6D33338732FFCEB0B'){
    throw 'Install the matching B721 Weather plugin first.'
}
if ((Get-FileHash -LiteralPath "$radar\win_x64\OpenWXR.xpl").Hash -ne '8BA76F458D6F9A61F92C34152102D81AAFA3C85D8DD065992F81BDEF5A6F7595'){
    throw 'OpenWXR v0.2 for Windows (1a446e8) is required.'
}
if ($hash -eq $target){Write-Output 'Shared scan already configured.';return}
$inputText=[IO.File]::ReadAllText($cfg)
$outputText=[regex]::Replace($inputText,'(mode/[01]/colors/[0-4]/rgba = )[0-9a-f]+','${1}00000000')
$outputText+="`n# B721Weather shared WX-MAP 1a446e8`n"
$bytes=[Text.UTF8Encoding]::new($false).GetBytes($outputText)
$sha=[Security.Cryptography.SHA256]::Create()
try{$digest=[BitConverter]::ToString($sha.ComputeHash($bytes)).Replace('-','')}finally{$sha.Dispose()}
if($digest -ne $target){throw 'Output check failed. No changes made.'}
if($PSCmdlet.ShouldProcess($cfg,'Back up configuration and enable shared WX/MAP rendering')){
    $backup="$cfg.before-shared-scan"
    if(Test-Path -LiteralPath $backup){throw "Backup exists. Preserve it before retrying: $backup"}
    [IO.File]::Copy($cfg,$backup,$false)
    try{
        [IO.File]::WriteAllBytes($cfg,$bytes)
        if((Get-FileHash -LiteralPath $cfg).Hash -ne $target){throw 'Verification failed.'}
    }catch{
        [IO.File]::Copy($backup,$cfg,$true)
        throw
    }
    Write-Output "Shared scan enabled. Backup: $backup"
}