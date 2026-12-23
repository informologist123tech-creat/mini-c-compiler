# Mini C Compiler API

## Expected project layout

COMPILER_PROJECT/
- compiler_source/compiler/ccompiler.exe
- compiler_source/compiler/vm.exe
- mini-c-compiler-frontend/
- compiler-api/main.py
- compiler-api/requirements.txt

The API calls the existing Windows executables. It does not reimplement the compiler.

## Install (PowerShell)

Open a VS Code terminal in `COMPILER_PROJECT/compiler-api`:

```powershell
py -m venv .venv
.\.venv\Scripts\Activate.ps1
py -m pip install -r requirements.txt
```

If PowerShell blocks activation, use:

```powershell
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
```

## Run

From `COMPILER_PROJECT/compiler-api`:

```powershell
py -m uvicorn main:app --reload --host 127.0.0.1 --port 8000
```

Open http://127.0.0.1:8000/health and confirm both executable checks are true.
API docs: http://127.0.0.1:8000/docs

## Frontend

The supplied App.jsx already uses `http://127.0.0.1:8000` as its default API URL.
Start Vite in a separate terminal from `mini-c-compiler-frontend`:

```powershell
npm.cmd run dev
```

## Important

This is a local development bridge. Do not expose this API publicly as-is.
Public deployments need stronger sandboxing, process/resource limits, authentication,
and a deployment-compatible compiler build. The VM timeout helps stop accidental
infinite loops but is not a complete security sandbox.
