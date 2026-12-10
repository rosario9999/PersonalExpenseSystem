# Sistema di Gestione delle Spese Personali e del Budget

Applicazione console in C++ con database SQLite.

## Requisiti
- Compilatore: GCC / MinGW (es. TDM-GCC tramite Dev-C++)
- Librerie standard C++: `iostream`, `string`, `iomanip`, `limits`
- SQLite amalgamation (`sqlite3.c` e `sqlite3.h`) in locale dentro `src/`

## Compilazione
Aprire il terminale nella cartella `src/` ed eseguire:

```bash
gcc -D_WIN32_WINNT=0x0601 -c sqlite3.c -o sqlite3.o
g++ -std=c++11 main.cpp sqlite3.o -o spese.exe
```

## Avvio
Dalla cartella `src/`, eseguire:

```bash
./spese.exe
```

Su Prompt dei comandi di Windows (cmd):

```bat
spese.exe
```
