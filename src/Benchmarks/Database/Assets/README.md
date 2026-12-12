# Database benchmark inputs

`SqliteDocuments/` holds the data the SQLite benchmark loads into its database (`documents.txt` lists the order):

| File | Content |
|---|---|
| `bills.tsv` | The listing of the bills of the 119th US Congress from the govinfo bulk data (`BILLS/119/{1,2}/<type>`, 16 listings, 2026-12-12; public domain): name, type, number, version, session, size, last modified; 24,277 rows |
| `book.txt` | Pride and Prejudice (Project Gutenberg #1342, public domain), the text between the START and END markers, one paragraph per line; 2,509 paragraphs |

Made with `docs/development/spread-sweep-results/candidates-2026-12-12/inputs/make-inputs.py`.

sha256:

    dd1018f6539f45223f9e6ff7680bd048da9f5dd099da13d35bbe0839652837e4  bills.tsv
    bdcf61e08782569b9a62a1601fe233dbd2f608fbee675e93c45a39521765dfb5  book.txt
