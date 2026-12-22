# Test completions/_tern in an interactive zsh.
#
#   zsh -f check_zsh_completion.zsh <test program> <completion directory> <work directory>
#
# The test program holds the tests of main_passing.cpp. Exit code 77 means that this zsh cannot run the test.

zmodload zsh/zpty || exit 77

typeset program=${1:A} completions=${2:A} work=${3:A}
typeset spaced='with space (1)'

rm -rf -- $work
mkdir -p -- $work/$spaced && cd -- $work || exit 1

ln -s -- $program tests.tern
ln -s -- $program $spaced/tests.tern
ln -s -- $program plain
: >redirected.txt

# writes down how it is called. cat would wait forever if the standard input were the terminal.
cat >fake.tern <<'END'
#!/bin/sh
echo "$@" >>calls.log
cat >/dev/null
echo fake.one
echo fake.two
END
cat >broken.tern <<'END'
#!/bin/sh
echo garbage
printf 'broken%s\n' -message >&2
exit 1
END
chmod +x fake.tern broken.tern

# The shell under test. Ctrl+X Ctrl+W writes the command line to the file "buffer" and clears it.
cat >setup.zsh <<END
PROMPT=
HOME=${(qq)work}
bindkey -e
fpath=(${(qq)completions} \$fpath)
autoload -Uz compinit && compinit -D -u
dump-buffer() {
    print -rn -- "\$BUFFER" >buffer.tmp && mv buffer.tmp buffer
    BUFFER=
}
zle -N dump-buffer
bindkey '^X^W' dump-buffer
zle-line-init() { : >ready }
zle -N zle-line-init
END

typeset terminal # what the shell wrote since the last key strokes
integer failures=0

# Wait up to 10 seconds for a file. Read the output meanwhile, so that the shell is never blocked.
wait_for() {
    local chunk
    integer tries
    for ((tries = 0; tries < 200; ++tries)); do
        while zpty -r -t shell chunk 2>/dev/null; do terminal+=$chunk; done
        [[ -e $1 ]] && return 0
        sleep 0.05
    done
    return 1
}

give_up() {
    print -r -- "FAIL $1: no answer within 10 seconds. The terminal shows:"
    print -r -- ${(V)terminal}
    zpty -d shell
    exit 1
}

fail() {
    print -r -- "FAIL $1"
    (( ++failures ))
}

# check <name> <typed text> <expected command line after one Tab>
check() {
    rm -f buffer
    terminal=
    zpty -w -n shell "$2"$'\t\C-x\C-w'
    wait_for buffer || give_up $1
    local result="$(<buffer)"
    if [[ $result == "$3" ]]; then
        print -r -- "PASS $1"
    else
        fail "$1: '$2' gave '$result' and not '$3'"
    fi
}

export TERM=xterm
zpty shell zsh -f -i || exit 77
zpty -w shell 'source ./setup.zsh'
wait_for ready || give_up setup

check 'option name' './tests.tern --col' './tests.tern --color='
check 'option value' './tests.tern --color=al' './tests.tern --color=always '
check 'test name' './tests.tern --filter Numbers.f' './tests.tern --filter Numbers.first '
check 'test name after =' './tests.tern --filter=Numbers.s' './tests.tern --filter=Numbers.second '
check 'common start of names' './tests.tern --filter Nu' './tests.tern --filter Numbers.'
check 'second filter' './tests.tern --filter passing.plain --filter Numbers.s' \
    './tests.tern --filter passing.plain --filter Numbers.second '
check 'path with spaces' './with\ space\ \(1\)/tests.tern --filter Numbers.f' \
    './with\ space\ \(1\)/tests.tern --filter Numbers.first '
check 'path with ~' '~/tests.tern --filter Numbers.f' '~/tests.tern --filter Numbers.first '

check 'no options without .tern' './plain --col' './plain --col'
check 'no test names without .tern' './plain --filter Numbers.f' './plain --filter Numbers.f'

check 'file after >' './tests.tern > redir' './tests.tern > redirected.txt '
check 'file after 2>' './tests.tern --simple 2>redir' './tests.tern --simple 2>redirected.txt '
check 'file after <' './tests.tern --filter < redir' './tests.tern --filter < redirected.txt '

check 'names from a script' './fake.tern --filter ' './fake.tern --filter fake.'
typeset calls="$(<calls.log)"
[[ $calls == --list ]] || fail "one Tab has to run the program one time with --list, the calls were: ${(qq)calls}"

check 'failing program' './broken.tern --filter gar' './broken.tern --filter gar'
[[ $terminal != *broken-message* ]] || fail "the error output of the program is shown: ${(V)terminal}"

zpty -d shell
exit $(( failures > 0 ))
