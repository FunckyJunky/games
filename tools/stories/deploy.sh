#!/bin/bash
# deploy.sh "message": both stories to error.blue/signalman and /happyprince (unlisted)
set -e; cd /home/claude/games; git fetch -q origin main; git reset -q --hard origin/main
for x in "sig signalman The_Signal-Man" "pri happyprince The_Happy_Prince"; do set -- $x "$1"; D=public/$2; rm -rf $D; mkdir -p $D; cp /home/claude/st/$1/dist/* $D/
python3 - $D "${3//_/ }" <<'P'
import sys
p=sys.argv[1]+'/index.html';s=open(p).read();s=s.replace('<title>','<meta name="robots" content="noindex"><link rel="icon" href="icon-32.png"><link rel="apple-touch-icon" href="icon-192.png"><meta property="og:title" content="'+sys.argv[2]+'">\n<title>',1);open(p,'w').write(s);open(sys.argv[1]+'/version.txt','w').write('first scene\n')
P
git add $D; done
git commit -qm "signalman, happyprince: trailer button

Co-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>"; git -c push.negotiate=true push -q origin HEAD:main; H=$(git rev-parse HEAD)
for i in $(seq 1 45); do r=$(gh api repos/FunckyJunky/games/commits/$H/check-runs --jq '.check_runs[]|"\(.status) \(.conclusion)"'); case "$r" in *completed*) break;; esac; sleep 8; done; echo "$H $r"
