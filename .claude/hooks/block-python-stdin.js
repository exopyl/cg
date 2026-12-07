// PreToolUse hook (Bash, PowerShell): refuse any command that makes Python read
// its program from standard input (`python -`, `python -I -`, a pipe or heredoc
// into python, `python < file`, a bare REPL). Such a process blocks on stdin when
// the input is missing and cannot be killed by an agent.
// Allowed: `python -I script.py < /dev/null`, `python -c "..."`, `python -m mod`.
let raw = '';
process.stdin.on('data', (c) => (raw += c));
process.stdin.on('end', () => {
  let cmd = '';
  try {
    cmd = (JSON.parse(raw).tool_input || {}).command || '';
  } catch {
    process.exit(0);
  }
  // python in command position only: start of a line or after ; & | ( ,
  // optionally behind a path; never as an argument of another command.
  const lead = String.raw`(?:^|[;&|(])\s*(?:\S*[/\\])?`;
  const py = String.raw`(?:python3?|py)(?:\.exe)?`;
  const flags = String.raw`(?:\s+-[A-Za-z]+)*`;
  const patterns = [
    // program read from stdin through a bare `-` argument
    new RegExp(`${lead}${py}${flags}\\s+-(?=\\s|$|[<|;&)])`, 'm'),
    // pipe into python
    new RegExp(`\\|\\s*(?:\\S*[/\\\\])?${py}\\b`, 'm'),
    // heredoc or stdin redirect without a script argument
    new RegExp(`${lead}${py}${flags}\\s*<`, 'm'),
    // bare interpreter (REPL)
    new RegExp(`${lead}${py}${flags}\\s*(?:$|[;&|)])`, 'm'),
  ];
  if (patterns.some((re) => re.test(cmd))) {
    process.stdout.write(
      JSON.stringify({
        hookSpecificOutput: {
          hookEventName: 'PreToolUse',
          permissionDecision: 'deny',
          permissionDecisionReason:
            'Python ne doit jamais lire son programme sur l\'entrée standard (python -, pipe, heredoc, REPL). ' +
            'Écris le script dans un fichier avec l\'outil Write, puis lance `python -I chemin.py < /dev/null`.',
        },
      })
    );
  }
  process.exit(0);
});
