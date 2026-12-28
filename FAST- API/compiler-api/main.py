
import os
from pathlib import Path
import subprocess
import tempfile
from fastapi import FastAPI, Header, HTTPException
import secrets

from fastapi.middleware.cors import CORSMiddleware
from pydantic import BaseModel, Field

# Folder layout:
# COMPILER_PROJECT/
#   compiler_source/compiler/ccompiler.exe
#   compiler_source/compiler/vm.exe
#   compiler-api/main.py

PROJECT_ROOT = Path(__file__).resolve().parent.parent.parent

COMPILER_DIR = Path(
    os.getenv(
        "COMPILER_DIR",
        str(PROJECT_ROOT / "Backend" / "compiler")
    )
)

if os.name == "nt":
    COMPILER_EXE = COMPILER_DIR / "ccompiler.exe"
    VM_EXE = COMPILER_DIR / "vm.exe"
else:
    COMPILER_EXE = COMPILER_DIR / "ccompiler"
    VM_EXE = COMPILER_DIR / "vm"

    


print("PROJECT ROOT:", PROJECT_ROOT)
print("COMPILER DIR:", COMPILER_DIR)
print("COMPILER EXISTS:", COMPILER_EXE.exists())
print("VM EXISTS:", VM_EXE.exists())

COMPILE_TIMEOUT_SECONDS = 5
VM_TIMEOUT_SECONDS = 3
COMPILER_API_KEY = os.getenv("COMPILER_API_KEY", "")

app = FastAPI(
    title="Mini C Compiler API",
    description="Connects the React frontend to the existing C compiler and VM.",
    version="1.0.0",
)

# Frontend URLs allowed to communicate with this API.
# Multiple URLs can be separated by commas.
FRONTEND_ORIGINS = os.getenv(
    "FRONTEND_ORIGINS",
    "http://localhost:5173,http://127.0.0.1:5173,https://mini-c-compiler.informologist123tech.workers.dev"
)

app.add_middleware(
    CORSMiddleware,
    allow_origins=[
        origin.strip()
        for origin in FRONTEND_ORIGINS.split(",")
        if origin.strip()
    ],
    allow_credentials=False,
    allow_methods=["GET", "POST"],
    allow_headers=["Content-Type", "X-API-Key"],
)



class CompileRequest(BaseModel):
    code: str = Field(min_length=1, max_length=100_000)


@app.get("/")
def home():
    return {
        "message": "Mini C Compiler API is running",
        "compile_endpoint": "/compile",
        "health_endpoint": "/health",
    }


@app.get("/health")
def health():
    return {
        "status": "ok",
        "compiler_exists": COMPILER_EXE.is_file(),
        "vm_exists": VM_EXE.is_file(),
    }


@app.post("/compile")
def compile_and_run(
    request: CompileRequest,
    x_api_key: str | None = Header(default=None, alias="X-API-Key")
):
    if not COMPILER_API_KEY:
        raise HTTPException(
            status_code=503,
            detail="API password is not configured."
        )

    if not x_api_key or not secrets.compare_digest(
        x_api_key, COMPILER_API_KEY
    ):
        raise HTTPException(
            status_code=401,
            detail="Incorrect password."
        )
    # Check the exact executable paths before starting a process.
    missing = [
        str(path)
        for path in (COMPILER_EXE, VM_EXE)
        if not path.is_file()
    ]
    if missing:
        return {
            "assembly": "",
            "output": "",
            "errors": "Required executable not found: " + ", ".join(missing),
            "error": True,
        }

    # Each request gets its own temporary working directory. This avoids
    # two browser requests overwriting the same input.c/output.asm files.
    with tempfile.TemporaryDirectory(prefix="mini_c_compiler_") as temp_name:
        work_dir = Path(temp_name)
        source_path = work_dir / "input.c"
        assembly_path = work_dir / "output.asm"

        source_path.write_text(request.code, encoding="utf-8")

        # Step 1: Run the user's existing C compiler.
        try:
            compile_result = subprocess.run(
                [str(COMPILER_EXE), str(source_path), str(assembly_path)],
                cwd=str(work_dir),
                capture_output=True,
                text=True,
                encoding="utf-8",
                errors="replace",
                timeout=COMPILE_TIMEOUT_SECONDS,
                shell=False,
                check=False,
            )
        except subprocess.TimeoutExpired:
            return {
                "assembly": "",
                "output": "",
                "errors": "Compilation exceeded the time limit.",
                "error": True,
            }
        except OSError as exc:
            return {
                "assembly": "",
                "output": "",
                "errors": f"Could not start the C compiler: {exc}",
                "error": True,
            }

        if compile_result.returncode != 0:
            message = (compile_result.stderr or compile_result.stdout).strip()
            return {
                "assembly": "",
                "output": "",
                "errors": message or "Compilation failed.",
                "error": True,
            }

        if not assembly_path.is_file():
            return {
                "assembly": "",
                "output": "",
                "errors": "The compiler finished but did not create output.asm.",
                "error": True,
            }

        assembly = assembly_path.read_text(encoding="utf-8", errors="replace")

        # Step 2: Run the generated assembly in your existing virtual machine.
        try:
            vm_result = subprocess.run(
                [str(VM_EXE), str(assembly_path)],
                cwd=str(work_dir),
                capture_output=True,
                text=True,
                encoding="utf-8",
                errors="replace",
                timeout=VM_TIMEOUT_SECONDS,
                shell=False,
                check=False,
            )
        except subprocess.TimeoutExpired:
            return {
                "assembly": assembly,
                "output": "",
                "errors": "Program execution exceeded the time limit. Check for an infinite loop.",
                "error": True,
            }
        except OSError as exc:
            return {
                "assembly": assembly,
                "output": "",
                "errors": f"Could not start the virtual machine: {exc}",
                "error": True,
            }

        if vm_result.returncode != 0:
            message = (vm_result.stderr or vm_result.stdout).strip()
            return {
                "assembly": assembly,
                "output": vm_result.stdout,
                "errors": message or "Virtual machine execution failed.",
                "error": True,
            }

        return {
            "assembly": assembly,
            "output": vm_result.stdout,
            "errors": "",
            "error": False,
        }




