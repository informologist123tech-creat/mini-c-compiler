
@echo off
title C Compiler - Full Stack Application

set "ROOT=%~dp0"
set "API_DIR=%ROOT%FAST- API\compiler-api"
set "FRONTEND_DIR=%ROOT%Frontend\mini-c-compiler-frontend"
set "VENV_PY=%API_DIR%\.venv\Scripts\python.exe"

echo.
echo ==========================================
echo       C COMPILER - FULL STACK PROJECT
echo ==========================================
echo.

:: Check backend Python
if not exist "%VENV_PY%" (
    echo ERROR: Backend virtual environment not found!
    pause
    exit /b 1
)

:: Check frontend dependencies
if not exist "%FRONTEND_DIR%\node_modules" (
    echo ERROR: Frontend node_modules not found!
    pause
    exit /b 1
)

:: Check npm
where npm.cmd >nul 2>&1
if errorlevel 1 (
    echo ERROR: npm not found!
    pause
    exit /b 1
)

echo Starting FastAPI backend...

start "FastAPI Backend" /D "%API_DIR%" "%VENV_PY%" -m uvicorn main:app --reload --host 127.0.0.1 --port 8000

timeout /t 3 /nobreak >nul

echo Starting React frontend...

start "React Frontend" /D "%FRONTEND_DIR%" cmd.exe /k npm.cmd run dev

echo.
echo ==========================================
echo       BOTH SERVERS LAUNCHED
echo ==========================================
echo Backend:  http://127.0.0.1:8000
echo API Docs:  http://127.0.0.1:8000/docs
echo Frontend: http://localhost:5173
echo ==========================================
echo.

pause


