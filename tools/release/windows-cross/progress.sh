# shellcheck shell=bash
# A progress page for a long build: one HTML file, rewritten every two seconds, that a
# browser reloads by itself. Sourced by tools/release_build_windows_cross.sh, never run.
#
# WHY A FILE AND NOT A SERVER. A browser opening a file:// page cannot fetch another local
# file, so a page that polls a JSON status would need a web server running beside the
# build. A page that is rewritten whole, with <meta http-equiv="refresh">, needs nothing.
# When the build ends, the last rewrite slows the refresh to 10 s rather than dropping
# it, so a tab left open picks up the next run.
#
#   cw_progress_init <html> <title> <step name>...   declare every step up front, so the
#                                                    page shows what is still to come
#   cw_step <step name> <command...>                 run one step, its output to the
#                                                    terminal and to its own log
#   cw_progress_done                                 the final rewrite
#
# State is one line per step in <html>.state: name|state|start|end|log, where state is
# pending, running, ok or failed and start/end are epoch seconds.
#
# Runs on the host, so it is written for bash 3.2 and BSD date, which is what macOS has:
# no $BASHPID, no `date -d`.

CW_PROGRESS_HTML=""
CW_PROGRESS_TITLE=""
CW_PROGRESS_PID=""

cw_progress_init() {
    CW_PROGRESS_HTML=$1; CW_PROGRESS_TITLE=$2; shift 2
    mkdir -p "$(dirname "$CW_PROGRESS_HTML")" "$(dirname "$CW_PROGRESS_HTML")/logs"
    : > "$CW_PROGRESS_HTML.state"
    local s
    for s in "$@"; do echo "$s|pending|||" >> "$CW_PROGRESS_HTML.state"; done
    CW_PROGRESS_STARTED=$(date +%s)
    CW_PROGRESS_STARTED_TEXT=$(date '+%Y-%m-%d %H:%M:%S')
    _cw_progress_render live main
    # The rewriter stops by itself when the build's shell is gone, so a killed build
    # does not leave it behind.
    ( parent=$$; while kill -0 "$parent" 2>/dev/null; do _cw_progress_render live bg; sleep 2; done ) &
    CW_PROGRESS_PID=$!
    echo "==> progress page: file://$CW_PROGRESS_HTML"
}

_cw_progress_set() {   # name state [start] [end] [log]
    local tmp="$CW_PROGRESS_HTML.state.tmp"
    awk -F'|' -v OFS='|' -v n="$1" -v st="$2" -v a="${3:-}" -v b="${4:-}" -v l="${5:-}" \
        '$1 == n { $2 = st; if (a != "") $3 = a; if (b != "") $4 = b; if (l != "") $5 = l } { print }' \
        "$CW_PROGRESS_HTML.state" > "$tmp" && mv "$tmp" "$CW_PROGRESS_HTML.state"
}

_cw_html_escape() { sed -e 's/&/\&amp;/g' -e 's/</\&lt;/g' -e 's/>/\&gt;/g'; }

_cw_fmt_secs() { printf '%dm %02ds' $(($1 / 60)) $(($1 % 60)); }

# $1 = live | final; $2 = who writes (main | bg), which keeps the two writers' temporary
# files apart: bash 3.2 has no $BASHPID, and $$ is the same in the background subshell.
_cw_progress_render() {
    local now name state start end log row cls mark took tail_log="" tail_name=""
    now=$(date +%s)
    {
        echo '<!DOCTYPE html><html lang="en"><head><meta charset="utf-8">'
        # A finished page still reloads, more slowly, so a tab left open from one run
        # follows the next run (they share the file).
        if [ "$1" = live ]; then echo '<meta http-equiv="refresh" content="2">'
        else echo '<meta http-equiv="refresh" content="10">'; fi
        echo "<title>$CW_PROGRESS_TITLE</title><style>"
        cat <<'CSS'
:root { color-scheme: light dark; --ok: #2e8b57; --bad: #c0392b; --run: #2f6fdb; --dim: #888; }
body { font: 15px/1.45 system-ui, sans-serif; max-width: 980px; margin: 2rem auto; padding: 0 1rem; }
h1 { font-size: 1.3rem; margin-bottom: .2rem; }
.sub { color: var(--dim); margin-bottom: 1.2rem; }
table { border-collapse: collapse; width: 100%; }
td { padding: .45rem .6rem; border-bottom: 1px solid #8884; vertical-align: top; }
td.mark { width: 1.6rem; text-align: center; font-weight: bold; }
tr.ok .mark { color: var(--ok); } tr.failed .mark, tr.failed .state { color: var(--bad); }
tr.running .mark, tr.running .state { color: var(--run); } tr.pending { color: var(--dim); }
td.time { text-align: right; white-space: nowrap; font-variant-numeric: tabular-nums; }
td.log { font-size: .85em; color: var(--dim); }
h2 { font-size: 1rem; margin-top: 1.6rem; }
pre { background: #8881; padding: .8rem; overflow-x: auto; font-size: 12.5px; line-height: 1.35; white-space: pre-wrap; }
CSS
        echo '</style></head><body>'
        echo "<h1>$CW_PROGRESS_TITLE</h1>"
        echo "<div class=sub>Started $CW_PROGRESS_STARTED_TEXT, $( [ "$1" = live ] && echo "running for" || echo "took" ) $(_cw_fmt_secs $((now - CW_PROGRESS_STARTED))). Updated $(date '+%H:%M:%S').</div>"
        echo '<table>'
        while IFS='|' read -r name state start end log; do
            case $state in
                ok) mark='&#10003;'; took=$(_cw_fmt_secs $((end - start))) ;;
                failed) mark='&#10007;'; took=$(_cw_fmt_secs $((end - start))); tail_log=$log; tail_name=$name ;;
                running) mark='&#9679;'; took=$(_cw_fmt_secs $((now - start))); tail_log=$log; tail_name=$name ;;
                *) mark='&#9675;'; took="" ;;
            esac
            echo "<tr class=$state><td class=mark>$mark</td><td>$name</td><td class=state>$state</td><td class=time>$took</td><td class=log>${log:+${log##*/}}</td></tr>"
        done < "$CW_PROGRESS_HTML.state"
        echo '</table>'
        # A Ninja build prints "[n/N] ..." per finished job: show the latest as a bar.
        if [ -n "$tail_log" ] && [ -f "$tail_log" ]; then
            local frac done_n total
            frac=$(grep -oE '^\[[0-9]+/[0-9]+\]' "$tail_log" | tail -1 | tr -d '[]') || true
            if [ -n "$frac" ]; then
                done_n=${frac%/*}; total=${frac#*/}
                echo "<h2>$tail_name: $done_n of $total build steps ($((100 * done_n / total))%)</h2>"
                echo "<progress max=$total value=$done_n style='width:100%;height:1.2rem'></progress>"
            fi
        fi
        if [ -n "$tail_log" ] && [ -f "$tail_log" ]; then
            echo "<h2>Last 40 lines of: $tail_name</h2><pre>"
            tail -n 40 "$tail_log" | _cw_html_escape
            echo '</pre>'
        fi
        echo '</body></html>'
    } > "$CW_PROGRESS_HTML.${2:-main}.tmp" && mv "$CW_PROGRESS_HTML.${2:-main}.tmp" "$CW_PROGRESS_HTML"
}

cw_step() {
    local name=$1; shift
    local log rc
    log="$(dirname "$CW_PROGRESS_HTML")/logs/$(echo "$name" | tr -c 'A-Za-z0-9\n' '-' | tr -s '-').log"
    : > "$log"
    _cw_progress_set "$name" running "$(date +%s)" "" "$log"
    echo "==> $name"
    set +e
    # set -e inside the subshell, so a failing command stops its step: the pipe into tee
    # would otherwise run the step with errexit off.
    ( set -e; "$@" ) 2>&1 | tee -a "$log"
    rc=${PIPESTATUS[0]}
    set -e
    if [ "$rc" -eq 0 ]; then
        _cw_progress_set "$name" ok "" "$(date +%s)"
    else
        _cw_progress_set "$name" failed "" "$(date +%s)"
        echo "FAIL: $name (exit $rc); log: $log" >&2
    fi
    return "$rc"
}

cw_progress_done() {
    if [ -n "$CW_PROGRESS_PID" ]; then
        kill "$CW_PROGRESS_PID" 2>/dev/null || true
        wait "$CW_PROGRESS_PID" 2>/dev/null || true
    fi
    _cw_progress_render final main
}
