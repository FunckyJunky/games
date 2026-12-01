#!/bin/bash
# fetch_sources.sh: gets the open dictionaries TOLK-CUBE is built from into $TOLK_RAW (default /tmp/tolkraw).
# Then: python3 tools/tolk/build_tolk.py   (writes public/tolk/data/)
#
#   Wiktionary (CC BY-SA)          via kaikki.org / wiktextract, packed by xxyzz/Proficiency (GitHub releases):
#                                  nl_en (Dutch words, English meanings), uk_en (Ukrainian words, English meanings,
#                                  word forms with stress), nl_nl (Dutch words, Dutch meanings, Dutch word forms)
#   dmklinger/ukrainian (CC BY-SA) Ukrainian -> English from Wiktionary + DBnary, stressed forms, word frequency
#   Tatoeba (CC BY 2.0 FR)         Dutch-Ukrainian sentence pairs (Helsinki-NLP/Tatoeba-Challenge test/dev sets)
#   FreeDict (GPL)                 nld-eng, eng-nld (freedict/fd-dictionaries)
#   Open Dutch WordNet (CC BY-SA)  Dutch synonyms (cltl/OpenDutchWordnet)
#   mythes-uk (Debian/LibreOffice) Ukrainian synonyms
set -e
R=${TOLK_RAW:-/tmp/tolkraw}
mkdir -p $R/proficiency $R/dmklinger $R/tatoeba $R/freedict $R/odwn $R/mythes
T=$(mktemp -d)
for f in nl_en uk_en nl_nl; do
  [ -f $R/proficiency/$f.tar.bz2 ] || curl -sfL -o $R/proficiency/$f.tar.bz2 https://github.com/xxyzz/Proficiency/releases/download/v1.2.1/$f.tar.bz2
  mkdir -p $R/proficiency/$f && tar xjf $R/proficiency/$f.tar.bz2 -C $R/proficiency/$f
done
g() {  # g OWNER/REPO FILE... : files from a GitHub repo, without the rest of it
  local d=$T/$(basename $1); local r=$1; shift
  [ -d $d ] || git -c gc.auto=0 clone -q --depth 1 --filter=blob:none --no-checkout https://github.com/$r $d
  git -C $d -c gc.auto=0 checkout -q HEAD -- "$@"
}
g dmklinger/ukrainian words.json && cp $T/ukrainian/words.json $R/dmklinger/
g freedict/fd-dictionaries nld-eng/nld-eng.tei eng-nld/eng-nld.tei && cp $T/fd-dictionaries/*/*.tei $R/freedict/
g cltl/OpenDutchWordnet editor/server/data/odwn_orbn_gwg-LMF_1.5.xml.gz && cp $T/OpenDutchWordnet/editor/server/data/*.gz $R/odwn/
git -c gc.auto=0 clone -q --depth 1 --filter=blob:none --no-checkout https://github.com/Helsinki-NLP/Tatoeba-Challenge $T/tc
F=$(git -C $T/tc ls-tree -r HEAD --name-only | grep nld-ukr | grep -v models/)
git -C $T/tc -c gc.auto=0 checkout -q HEAD -- $F
(cd $T/tc && for f in $F; do case $f in *.gz) zcat $f;; *) cat $f;; esac; done) | awk -F'\t' 'NF>=4' | sort -u > $R/tatoeba/nld-ukr.tsv
(cd $T && apt-get download mythes-uk >/dev/null 2>&1 && dpkg -x mythes-uk_*.deb m && cp m/usr/share/mythes/th_uk_UA_v2.dat $R/mythes/)
rm -rf $T
ls -la $R/*
