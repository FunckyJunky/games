#!/bin/bash
# one.sh: error.blue/other/glovia is the same page as error.blue/glovia (the one app); only its icon and manifest are its own. Run it after every change in public/glovia/index.html.
cd "$(dirname "$0")/../../public"; sed 's#href="manifest.webmanifest"#href="/other/glovia/manifest.webmanifest"#;s#href="icon-#href="/other/glovia/icon-#g' glovia/index.html > other/glovia/index.html
