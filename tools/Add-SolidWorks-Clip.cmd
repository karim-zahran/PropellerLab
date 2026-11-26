@echo off
setlocal
if "%~1"=="" goto usage
if not exist "%~f1" goto usage
set "clip=%~f1"
pushd "%~dp0.."
where ffmpeg.exe >nul 2>&1
if errorlevel 1 (
  echo This optional editing step requires FFmpeg on the PATH.
  goto failed
)
if not exist "output" mkdir "output"
ffmpeg -hide_banner -loglevel error -n -i "media\PropellerLab-Demo.mp4" -i "%clip%" -filter_complex "[0:v]trim=duration=33,setpts=PTS-STARTPTS,fps=30,setsar=1,format=yuv420p[a];[1:v]setpts=PTS-STARTPTS,fps=30,scale=1080:1080:force_original_aspect_ratio=decrease:force_divisible_by=2,pad=1080:1080:(ow-iw)/2:(oh-ih)/2:color=0x0d1019,setsar=1,format=yuv420p,tpad=stop_mode=clone:stop_duration=7,trim=duration=7,setpts=PTS-STARTPTS[b];[a][b]concat=n=2:v=1:a=0[v]" -map "[v]" -map "0:a:0?" -c:a copy -c:v libx264 -crf 18 -pix_fmt yuv420p -movflags +faststart "output\PropellerLab-with-SolidWorks.mp4"
if errorlevel 1 goto failed
echo Saved output\PropellerLab-with-SolidWorks.mp4
popd
pause
exit /b 0
:failed
echo If the output file already exists, rename it before saving another edition.
popd
pause
exit /b 1
:usage
echo Drag your SolidWorks video onto this file.
pause
exit /b 1
