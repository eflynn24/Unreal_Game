param([int]$DurationSeconds=600)
$ErrorActionPreference='Stop'
$Root='C:\Users\elain\UnrealBuild\EvergreenVentures-ReceptionMilestone'
$Out="$Root\Evidence\Refinement"
New-Item -ItemType Directory -Force $Out | Out-Null
$ffmpeg="$env:LOCALAPPDATA\Microsoft\WinGet\Packages\Gyan.FFmpeg.Essentials_Microsoft.Winget.Source_8wekyb3d8bbwe\ffmpeg-9.0.2-essentials_build\bin\ffmpeg.exe"
$game=Get-Process UnrealEditor -ErrorAction Stop | Where-Object {$_.MainWindowHandle -ne [IntPtr]::Zero} | Select-Object -First 1
$WindowInput="title=$($game.MainWindowTitle)"
$audio=Start-Process "$Root\Saved\RecordingEnv\Scripts\python.exe" -ArgumentList @("$Root\Tools\RecordLoopback.py","$Out\Tutorial-loopback.wav",$DurationSeconds) -RedirectStandardOutput "$Out\loopback.log" -RedirectStandardError "$Out\loopback-error.log" -PassThru
& $ffmpeg -hide_banner -loglevel warning -y -f gdigrab -framerate 30 -draw_mouse 0 -i $WindowInput -t $DurationSeconds -an -vf 'scale=1280:-2' -c:v libx264 -preset ultrafast -crf 24 -pix_fmt yuv420p "$Out\Tutorial-continuous-video.mp4" > "$Out\video-capture.log" 2>&1
$audio.WaitForExit()
& $ffmpeg -hide_banner -loglevel warning -y -i "$Out\Tutorial-continuous-video.mp4" -i "$Out\Tutorial-loopback.wav" -map 0:v -map 1:a -c:v copy -c:a aac -b:a 160k -shortest "$Out\Tutorial-continuous.mp4"
