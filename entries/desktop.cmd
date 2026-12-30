@echo off
cd /d "%~dp0"
where pyw >nul 2>nul && (start "" pyw -3 desktop.pyw & exit /b)
where pythonw >nul 2>nul && (start "" pythonw desktop.pyw & exit /b)
where py >nul 2>nul && (py -3 desktop.pyw & exit /b)
where python >nul 2>nul && (python desktop.pyw & exit /b)
echo Python 3 was not found. Install Python 3 from https://www.python.org/downloads/ and tick "Add python.exe to PATH".
pause
