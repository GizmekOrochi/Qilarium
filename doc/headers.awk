# Run from the repository root with the public headers in sorted order.
# Quote every source line so headers can be browsed over file:// without fetch.
BEGIN { print "const HEADERS = {" }
FNR == 1 {
    if (NR > 1) print "\","
    path = FILENAME
    sub(/^src\/include\//, "", path)
    printf "  \"%s\":\"", path
}
{
    gsub(/\\/, "\\\\\\\\")
    gsub(/"/, "\\\"")
    gsub(/\r/, "")
    gsub(/\t/, "\\t")
    gsub(/</, "\\x3c")
    printf "%s\\n", $0
}
END { print "\"\n};" }

