# error.blue/books: the bookcase

Every book game is a book in it. **New book game = one entry in `src/shelf.js`** (title, author, url, colours, size, a drawing for the cover and a small mark for the spine), then `npm i && ./build.sh` and copy `dist/` (app.js) to `public/books/`.
The first 8 books stand in the middle, 9 to 16 right, 17 to 24 left (sides are only seen on wide screens: on phones make the case move first).
Built with the realism-12 kit (`src/kit`). Step 8 (water caustics) is left out: there is no water. `src/logos.js` holds the drawn logos of the three story games.
Candide opens its claude.ai page: it isn't on error.blue yet.
`shot.py 390x844 out.jpg "4:|2:shelf.take(0)"` takes pictures, `t.py` taps every book.
