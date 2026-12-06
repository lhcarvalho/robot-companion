param([Parameter(Mandatory=$true)][string]$OutputDir)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Speech
$voiceName = 'Microsoft Maria Desktop'
$wav = Join-Path $OutputDir 'pato-frase.wav'
$s = [System.Speech.Synthesis.SpeechSynthesizer]::new()
try {
  $s.SelectVoice($voiceName)
  if ($s.Voice.Culture.Name -ne 'pt-BR') { throw 'Voz pt-BR nao encontrada.' }
  $fmt = [System.Speech.AudioFormat.SpeechAudioFormatInfo]::new(
    48000, [System.Speech.AudioFormat.AudioBitsPerSample]::Sixteen,
    [System.Speech.AudioFormat.AudioChannel]::Mono)
  $s.Rate = -1
  $s.SetOutputToWaveFile($wav, $fmt)
  $s.Speak('Oi, eu sou o Pato!')
  $s.SetOutputToNull()
} finally { $s.Dispose() }
$b = [IO.File]::ReadAllBytes($wav)
if ($b.Length -lt 44 -or [Text.Encoding]::ASCII.GetString($b,0,4) -ne 'RIFF' -or
    [Text.Encoding]::ASCII.GetString($b,8,4) -ne 'WAVE') { throw 'WAV invalido' }
$fmtOk = $false; $pcm = $null
for ($i=12; $i+8 -le $b.Length;) {
  $id = [Text.Encoding]::ASCII.GetString($b,$i,4)
  $size = [BitConverter]::ToUInt32($b,$i+4); $start = $i+8
  if ($size -gt $b.Length-$start) { throw 'Chunk WAV invalido' }
  if ($id -eq 'fmt ' -and $size -ge 16) {
    $fmtOk = [BitConverter]::ToUInt16($b,$start) -eq 1 -and
      [BitConverter]::ToUInt16($b,$start+2) -eq 1 -and
      [BitConverter]::ToUInt32($b,$start+4) -eq 48000 -and
      [BitConverter]::ToUInt16($b,$start+14) -eq 16
  } elseif ($id -eq 'data') {
    if (($size % 2) -ne 0 -or $size -eq 0 -or $size -gt 480000) { throw 'Duracao fora do limite' }
    $pcm = [int16[]]::new($size/2)
    [Buffer]::BlockCopy($b,$start,$pcm,0,$size)
  }
  $i = $start+$size+($size%2)
}
if (-not $fmtOk -or -not $pcm) { throw 'Esperado PCM mono de 48 kHz e 16 bits.' }
$peak = 0
foreach ($v in $pcm) { $peak = [Math]::Max($peak,[Math]::Abs([int]$v)) }
if ($peak -lt 1000) { throw 'Sintese quase silenciosa' }
$scale = [Math]::Min(2.0,14000.0/$peak)
$sb = [Text.StringBuilder]::new()
[void]$sb.AppendLine('#pragma once')
[void]$sb.AppendLine('#include <stdint.h>')
[void]$sb.AppendLine('alignas(4) static const int16_t frase_pcm[] = {')
for ($j=0; $j -lt $pcm.Length; $j++) {
  $x = [int][Math]::Round($pcm[$j]*$scale)
  [void]$sb.Append("$x,")
  if (($j % 24) -eq 23) { [void]$sb.AppendLine() }
}
[void]$sb.AppendLine('};')
[IO.File]::WriteAllText((Join-Path $OutputDir 'frase_pcm.h'),$sb.ToString(),[Text.Encoding]::ASCII)
"VOICE=$voiceName PCM_SAMPLES=$($pcm.Length) PCM_SOURCE_PEAK=$peak"
