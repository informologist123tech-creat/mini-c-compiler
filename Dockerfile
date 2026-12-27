
FROM python:3.12-slim

# Install C build tools and development headers
RUN apt-get update && apt-get install -y --no-install-recommends build-essential \
    && rm -rf /var/lib/apt/lists/*
    


# Build the original C compiler for Linux
WORKDIR /app/compiler

COPY Backend/compiler/ ./

RUN gcc -std=c11 -O2 \
    -o ccompiler \
    main.c lexer.c parser.c symtab.c codegen.c error.c

# Build the virtual machine for Linux
RUN gcc -std=c11 -O2 -o vm vm.c

# Install FastAPI dependencies
WORKDIR /app

COPY ["FAST- API/compiler-api/requirements.txt", "/app/requirements.txt"]

RUN pip install --no-cache-dir -r requirements.txt

# Copy backend application
COPY ["FAST- API/compiler-api/main.py", "/app/api/main.py"]

WORKDIR /app/api

ENV COMPILER_DIR=/app/compiler
ENV PYTHONUNBUFFERED=1

EXPOSE 3000


CMD ["sh", "-c", "uvicorn main:app --host 0.0.0.0 --port ${PORT:-3000}"]

