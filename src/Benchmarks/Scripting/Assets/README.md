# Scripting benchmark inputs

`JavaScriptDocuments/` holds what the JavaScript benchmark loads (`documents.txt` lists the order):

| File | Content |
|---|---|
| `marked.umd.js` | marked 18.4.1 (`lib/marked.umd.js` of the npm package; MIT, [LICENSE.marked](LICENSE.marked)), a Markdown to HTML renderer |
| `acorn.js` | acorn 8.19.2 (`dist/acorn.js` of the npm package; MIT, [LICENSE.acorn](LICENSE.acorn)), a JavaScript parser |
| `docs.md` | Five of Elpida's own documents (`docs/development/{README,android,reference-run,scoring,code-parity}.md` at commit dc8f24e1, GPLv3), joined with NUL characters |

The benchmark renders each document of `docs.md` with marked, then parses marked's source with acorn.

sha256 (npm packages: marked-18.4.1.tgz `1fff39e398ee8031cdb36acf7e9573885641553c69ffc60e40fc100924aeaad0`,
acorn-8.19.2.tgz `1ba033910f0e1ad8619193ab37c1319eaea004a103501f346585732f4bf1cba8`):

    37cbf86d5a315ddec5bfdbe48e4faa381d58f15bd1fc8d2b304d7dd72adff6bb  marked.umd.js
    840268a5cb67a29a8a1e69db9fd1ed42bcb21f0ba9946c23e557c108247960dc  acorn.js
    86f26509df848037f21eebf25754de214e458db4d9970aa151081148d48fec22  docs.md
