import Prism from "prismjs";
import "prismjs/components/prism-c";

import React, { useEffect, useMemo, useRef, useState } from "react";
import {
  Play, RotateCcw, Copy, Check, Download, ChevronDown,
  Terminal, Code2, AlertCircle, CheckCircle2, LoaderCircle, Sun, Moon
} from "lucide-react";

const API_URL = (import.meta.env.VITE_API_URL || "http://127.0.0.1:8000").replace(/\/$/, "");
const STORAGE_KEY = "mini_c_compiler_code_v1";

const starterCode = `int main() {
    int a = 10;
    int b = 20;
    int sum = a + b;

    print(sum);
    return 0;
}`;

const examples = {
  "Addition": starterCode,
  "While loop": `int main() {
    int i = 1;
    int total = 0;

    while (i < 6) {
        total = total + i;
        i = i + 1;
    }

    print(total);
    return 0;
}`,
  "Countdown": `int main() {
    int n = 5;

    while (n > 0) {
        print(n);
        n = n - 1;
    }

    return 0;
}`,
  "Fibonacci": `int main() {
    int a = 0;
    int b = 1;
    int i = 0;

    while (i < 10) {
        print(a);
        int next = a + b;
        a = b;
        b = next;
        i = i + 1;
    }

    return 0;
}`,
  "Character": `int main() {
    char letter = 'A';
    print(letter);
    return 0;
}`
};

export default function App() {

  // Light and Dark Theme
  const [theme, setTheme] = useState(() => {
    return localStorage.getItem("mini-c-theme") || "light";
  });

  useEffect(() => {
    localStorage.setItem("mini-c-theme", theme);
  }, [theme]);

  function toggleTheme() {
    setTheme((current) => current === "light" ? "dark" : "light");
  }



  const [code, setCode] = useState(() => {
    try {
      return localStorage.getItem(STORAGE_KEY) || starterCode;
    } catch {
      return starterCode;
    }
  });
  const [output, setOutput] = useState("");
  const [apiPassword, setApiPassword] = useState("");
  const [assembly, setAssembly] = useState("");
  const [errors, setErrors] = useState("");
  const [activeTab, setActiveTab] = useState("output");
  const [status, setStatus] = useState("idle");
  const [elapsed, setElapsed] = useState("");
  const [selectedExample, setSelectedExample] = useState("Addition");
  const [copied, setCopied] = useState(false);
  const [lineCount, setLineCount] = useState(1);
  const editorRef = useRef(null);
  const gutterRef = useRef(null);
  const highlightRef = useRef(null);

  useEffect(() => {
    try {
      localStorage.setItem(STORAGE_KEY, code);
    } catch {
      // Local storage may be unavailable in private browsing.
    }
  }, [code]);

  useEffect(() => {
    setLineCount(Math.max(1, code.split("\n").length));
  }, [code]);

  const activeContent = activeTab === "output" ? output : activeTab === "assembly" ? assembly : errors;
  const lineNumbers = useMemo(
    () => Array.from({ length: lineCount }, (_, index) => index + 1),
    [lineCount]
  );

  async function compileAndRun() {
    if (!code.trim() || status === "running") return;

    setStatus("running");
    setOutput("");
    setAssembly("");
    setErrors("");
    setElapsed("");
    setActiveTab("output");

    const started = performance.now();

    try {
      const response = await fetch(`${API_URL}/compile`, {
        method: "POST",
        headers: {
          "Content-Type": "application/json",
          "X-API-Key": apiPassword
        },
        body: JSON.stringify({ code })
      });

      const data = await response.json().catch(() => ({}));

      if (!response.ok) {
        throw new Error(data.detail || data.error || `Server returned HTTP ${response.status}`);
      }

      const hasError = Boolean(data.error || data.errors);
      setOutput(data.output ?? "");
      setAssembly(data.assembly ?? "");
      setErrors(data.errors || (typeof data.error === "string" ? data.error : ""));
      setStatus(hasError ? "error" : "success");
      setActiveTab(hasError ? "errors" : "output");
    } catch (error) {
      setErrors(
        `${error.message}\n\nMake sure the FastAPI server is running at ${API_URL} and the /compile endpoint is available.`
      );
      setStatus("error");
      setActiveTab("errors");
    } finally {
      setElapsed(`${((performance.now() - started) / 1000).toFixed(2)} s`);
    }
  }

  function resetEditor() {
    setCode(starterCode);
    setSelectedExample("Addition");
    setOutput("");
    setAssembly("");
    setErrors("");
    setElapsed("");
    setStatus("idle");
    setActiveTab("output");
    editorRef.current?.focus();
  }

  function loadExample(event) {
    const name = event.target.value;
    setSelectedExample(name);
    setCode(examples[name]);
    setOutput("");
    setAssembly("");
    setErrors("");
    setElapsed("");
    setStatus("idle");
    setActiveTab("output");
  }

  async function copyContent() {
    if (!activeContent) return;
    try {
      await navigator.clipboard.writeText(activeContent);
      setCopied(true);
      window.setTimeout(() => setCopied(false), 1400);
    } catch {
      setCopied(false);
    }
  }

  function downloadContent() {
    if (!activeContent) return;
    const fileName = activeTab === "assembly"
      ? "output.asm"
      : activeTab === "errors"
        ? "compiler-errors.txt"
        : "output.txt";
    const blob = new Blob([activeContent], { type: "text/plain;charset=utf-8" });
    const url = URL.createObjectURL(blob);
    const link = document.createElement("a");
    link.href = url;
    link.download = fileName;
    link.click();
    URL.revokeObjectURL(url);
  }

  function handleEditorKeyDown(event) {
    if ((event.ctrlKey || event.metaKey) && event.key === "Enter") {
      event.preventDefault();
      compileAndRun();
      return;
    }

    if (event.key === "Tab") {
      event.preventDefault();
      const editor = event.currentTarget;
      const start = editor.selectionStart;
      const end = editor.selectionEnd;
      const updated = `${code.slice(0, start)}    ${code.slice(end)}`;
      setCode(updated);
      requestAnimationFrame(() => {
        editor.selectionStart = editor.selectionEnd = start + 4;
      });
    }
  }

  function syncScroll(event) {
    if (gutterRef.current) gutterRef.current.scrollTop = event.currentTarget.scrollTop;
  }

  function highlightCode(code) {
    return Prism.highlight(
      code,
      Prism.languages.c,
      "c"
    );
  }

  return (
    <div className="app" data-theme={theme}>
      <header className="topbar">
        <a className="brand" href="/" aria-label="Mini C Compiler home">
          <span className="brand-icon"><Code2 size={19} /></span>
          <span>Mini C Compiler</span>
        </a>
        <div style={{
          fontSize: "11px",
          color: "var(--muted)",
          fontWeight: "500",
          textAlign: "center"
        }}>
          Developed by <strong>Okasha Amir</strong> & <strong>Hassan Shiraz</strong>
        </div>
        <div className="topbar-right">
          <button
            className="theme-toggle"
            onClick={toggleTheme}
            type="button"
            title="Switch theme"
          >
            {theme === "light" ? <Moon size={16} /> : <Sun size={16} />}

            <span>
              {theme === "light" ? "Dark Mode" : "Light Mode"}
            </span>
          </button>

          <span className="language-label">
            <span className="language-dot" /> C
          </span>

          <span className="version-label">Online compiler</span>
        </div>
      </header>

      <main className="workspace">
        <div className="page-heading">
          <div>
            <h1>C Playground</h1>
            <p>Write your code, run it, and check the result.</p>
          </div>
          <label className="example-select">
            <span>Example</span>
            <div className="select-wrap">
              <select value={selectedExample} onChange={loadExample}>
                {Object.keys(examples).map((name) => <option key={name}>{name}</option>)}
              </select>
              <ChevronDown size={15} />
            </div>
          </label>
        </div>

        <section className="compiler-layout">
          <div className="panel editor-panel">
            <div className="panel-header">
              <div className="panel-heading">
                <Code2 size={16} />
                <span>main.c</span>
                <span className="file-tag">C</span>
              </div>
              <div className="editor-tools">
                <button className="text-button" onClick={resetEditor} title="Reset code">
                  <RotateCcw size={14} /> Reset
                </button>
              </div>
            </div>

            <div className="editor-area">
              <div className="line-gutter" ref={gutterRef} aria-hidden="true">
                {lineNumbers.map((number) => <span key={number}>{number}</span>)}
              </div>
              <div className="code-editor-wrap">

                {/* Syntax Highlighting Layer */}
                <pre
                  ref={highlightRef}
                  className="code-highlight"
                  aria-hidden="true"
                >
                  <code
                    dangerouslySetInnerHTML={{
                      __html: highlightCode(code) + "\n"
                    }}
                  />
                </pre>

                {/* Actual Code Editor */}
                <textarea
                  ref={editorRef}
                  className="code-editor code-input"
                  value={code}
                  onChange={(event) => {
                    setCode(event.target.value);
                    if (status !== "idle") setStatus("idle");
                  }}
                  onKeyDown={handleEditorKeyDown}
                  onScroll={(event) => {
                    syncScroll(event);

                    if (highlightRef.current) {
                      highlightRef.current.scrollTop =
                        event.target.scrollTop;

                      highlightRef.current.scrollLeft =
                        event.target.scrollLeft;
                    }
                  }}
                  spellCheck="false"
                  autoCapitalize="off"
                  autoComplete="off"
                  autoCorrect="off"
                  aria-label="C source code editor"
                />

              </div>
            </div>

            <div className="editor-footer">
              <span>{lineCount} lines</span>
              <span>Tab to indent <kbd>Ctrl</kbd> + <kbd>Enter</kbd> to run</span>
            </div>
            <div className="run-bar">
              <input
                type="password"
                placeholder="Enter your private compiler password"
                value={apiPassword}
                onChange={(event) => setApiPassword(event.target.value)}
                autoComplete="off"
              />
              <button className="run-button" onClick={compileAndRun} disabled={status === "running" || !code.trim() || !apiPassword.trim()}>
                {status === "running" ? <LoaderCircle size={16} className="spin" /> : <Play size={15} fill="currentColor" />}
                {status === "running" ? "Running..." : "Run code"}
              </button>
              <span className="run-hint">Your program runs on the Mini C compiler.</span>
            </div>
          </div>

          <div className="panel result-panel">
            <div className="panel-header result-header">
              <div className="panel-heading">
                <Terminal size={16} />
                <span>Result</span>
              </div>
              <div className="result-meta">
                {elapsed && <span className="elapsed">{elapsed}</span>}
                <span className={`status-pill ${status}`}>
                  {status === "running" ? <LoaderCircle size={12} className="spin" /> :
                    status === "success" ? <CheckCircle2 size={12} /> :
                      status === "error" ? <AlertCircle size={12} /> : <span className="status-dot" />}
                  {status === "running" ? "Running" : status === "success" ? "Finished" : status === "error" ? "Error" : "Ready"}
                </span>
              </div>
            </div>

            <div className="result-tabs" role="tablist" aria-label="Compiler result">
              <button className={activeTab === "output" ? "active" : ""} onClick={() => setActiveTab("output")} role="tab">Output</button>
              <button className={activeTab === "assembly" ? "active" : ""} onClick={() => setActiveTab("assembly")} role="tab">Assembly</button>
              <button className={activeTab === "errors" ? "active" : ""} onClick={() => setActiveTab("errors")} role="tab">
                Errors {errors && <span className="error-indicator" />}
              </button>
            </div>

            <div className="result-content">
              {activeContent ? (
                <pre className={activeTab === "errors" ? "result-text error-text" : "result-text"}>{activeContent}</pre>
              ) : (
                <div className="empty-result">
                  <div className="empty-icon"><Terminal size={20} /></div>
                  <strong>{activeTab === "output" ? "Output will appear here" : activeTab === "assembly" ? "No assembly yet" : "No errors"}</strong>
                  <p>{activeTab === "output" ? "Write a program and select Run code." : activeTab === "assembly" ? "Run your program to see the generated assembly." : "Compiler messages will be shown here."}</p>
                </div>
              )}
            </div>

            <div className="result-footer">
              <span>{activeTab === "output" ? "Standard output" : activeTab === "assembly" ? "Generated assembly" : "Compiler diagnostics"}</span>
              <div className="result-actions">
                <button className="icon-button" onClick={copyContent} disabled={!activeContent} title="Copy result">
                  {copied ? <Check size={15} /> : <Copy size={15} />}
                  <span>{copied ? "Copied" : "Copy"}</span>
                </button>
                <button className="icon-button" onClick={downloadContent} disabled={!activeContent} title="Download result">
                  <Download size={15} /><span>Save</span>
                </button>
              </div>
            </div>
          </div>
        </section>

        <footer className="page-footer">
          <span>
            © 2026 Mini C Compiler. All rights reserved.
          </span>

          <span>
            Compiler Backend & Virtual Machine: <strong>Hassan Shiraz</strong>
            {" | "}
            Frontend, FastAPI, Integration & Deployment : <strong>Okasha Amir</strong>
          </span>

          <span>
            Developed collaboratively by NED University students.
          </span>
        </footer>
      </main>
    </div>
  );
}




