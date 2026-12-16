@echo off
title AC TRIAC Integral Cycle Controller GUI Simulator
echo Launching Research-Grade AC TRIAC Waveform & DC-Bias Simulator...
python "%~dp0tools\triac_gui_simulator.py"
if %ERRORLEVEL% NEQ 0 (
    echo.
    echo Simulation encountered an error. Please make sure python, matplotlib, and numpy are installed.
    pause
)
