#!/bin/sh
set -u
if [ "$#" -ne 1 ]; then
    echo "Использование: $0 <путь_к_файлу>" >&2
    exit 1
fi
src=$1
if [ ! -f "$src" ] || [ ! -r "$src" ]; then
    echo "Файл не найден: $src" >&2
    exit 2
fi

outname=$(sed -n 's/.*Output:[ \t]*\([^ \t]*\).*/\1/p' "$src" | head -n 1)
if [ -z "$outname" ]; then
    echo "Не удалось определить Output: $src" >&2
    exit 3
fi

outname=$(basename "$outname")
tmpdir=

cleanup_exit(){
    code=$?
    trap - 0 1 2 3 13 15
    if [ -n "$tmpdir" ] && [ -d "$tmpdir" ]; then
        rm -rf "$tmpdir"
    fi
    exit "$code"
}
cleanup_signal(){
    signal=$1
    trap - 0 1 2 3 13 15
    if [ -n "$tmpdir" ] && [ -d "$tmpdir" ]; then
        rm -rf "$tmpdir"
    fi
    exit $((128 + signal))
}
trap cleanup_exit 0
trap 'cleanup_signal 1' 1
trap 'cleanup_signal 2' 2
trap 'cleanup_signal 3' 3
trap 'cleanup_signal 13' 13
trap 'cleanup_signal 15' 15

tmpdir=$(mktemp -d "${TMPDIR:-/tmp}/build.XXXXXX") || {
    echo "Не удалось создать временный каталог" >&2
    exit 4
}

case "$src" in
    *.c)
        if ! command -v cc >/dev/null 2>&1; then
            echo "Компилятор C не найден" >&2
            exit 5
        fi
        cc -Wall -Wextra -std=c11 -o "$tmpdir/$outname" "$src" ||{
            echo "Ошибка компиляции C" >&2
            exit 6
        }
        ;;
    *.cpp|*.cc|*.cxx)
        if ! command -v c++ >/dev/null 2>&1; then
            echo "Компилятор C++ не найден" >&2
            exit 5
        fi
        c++ -Wall -Wextra -std=c++17 -o "$tmpdir/$outname" "$src" || {
            echo "Ошибка компиляции C++" >&2
            exit 6
        }
        ;;
    *.tex)
        if ! command -v pdflatex >/dev/null 2>&1; then
            echo "pdflatex не найден" >&2
            exit 5
        fi
        case "$outname" in
            *.pdf)
                pdfname = $outname
                ;;
            *)
                pdfname = "$outname.pdf"
                ;;
        esac
        jobname=$(pdfname%.tex)
        pdflatex -interaction=nonstopmode -halt-on-error -output-directory="$tmpdir" -jobname="$jobname" "$src" >"$tmpdir/build.log" 2>&1 || {
            echo "Ошибка компиляции LaTeX" >&2
            exit 5
        }
        outname = $pdfname
        ;;
    *)
        echo "Неизвестный тип файла: $src" >&2
        exit 6
        ;;
esac

if [ ! -f "$tmpdir/$outname" ]; then
    echo "Файл вывода не создан" >&2
    exit 7
fi
cp "$tmpdir/$outname" "./$outname" || {
    echo "Не удалось скопировать файл вывода" >&2
    exit 8
}
echo "Файл создан: $outname"
exit 0