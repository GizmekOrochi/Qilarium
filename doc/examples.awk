# Run from the project root. Keep an offline copy of every listing in index.html.
# Input 1 is the test manifest. Input 2 is the handbook with marked listings.
function fail(message) {
    print "Documentation error: " message > "/dev/stderr"
    failed = 1
    exit 1
}
function readText(file, required,    line, value, count, status) {
    while ((status = getline line < file) > 0) {
        sub(/\r$/, "", line)
        value = value (count++ ? "\n" : "") line
    }
    close(file)
    if (required && (status < 0 || !count)) fail("missing or empty file " file)
    gsub(/&/, "\\&amp;", value)
    gsub(/</, "\\&lt;", value)
    gsub(/>/, "\\&gt;", value)
    return value
}
function stream(path, kind, label,    value) {
    value = readText(path, 0)
    if (length(value))
        printf "<div class=\"result %s\"><b>%s</b><pre>%s</pre></div>", kind, label, value
}
function render(file,    name, path, label) {
    name = file
    sub(/\.(qlm|cpp)$/, "", name)
    seen[name] = 1
    path = "doc/examples/" name
    printf "<pre tabindex=\"0\"><code>%s</code></pre></div>", readText("doc/examples/" file, 1)
    stream(path ".in", "inp", "Standard input")
    stream(path ".out", "out", "Output")
    if (code[name] == 1) label = "Expected error"
    else if (command[name] == "trace") label = "Trace · stderr"
    else label = "Diagnostic · stderr"
    if (code[name]) label = label " · exit " code[name]
    stream(path ".err", "err", label)
    print ""
}
NR == FNR {
    if (NF != 3 || $1 in command) fail("invalid test row " FNR)
    command[$1] = $2
    code[$1] = $3
    next
}
/^<!-- example / {
    if (inside || $3 !~ /^[A-Za-z0-9_-]+\.(qlm|cpp)$/) fail("invalid listing at line " FNR)
    inside = 1
    print
    render($3)
    next
}
/^<!-- \/example -->$/ {
    if (!inside) fail("unexpected closing marker at line " FNR)
    inside = 0
}
!inside {print}
END {
    if (!failed) {
        if (inside) fail("unclosed listing")
        for (name in command)
            if (!(name in seen)) fail("missing listing for " name)
    }
}
