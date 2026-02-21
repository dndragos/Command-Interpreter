# MiniShell (ncurses-based Unix Interpreter)

MiniShell este un interpretor de comenzi scris în C, construit folosind `ncurses`, care oferă un mediu interactiv similar unui shell Unix minimal. Proiectul este orientat spre înțelegerea mecanismelor low-level din Unix: procese, pipe-uri, redirecționări de descriptori și interacțiunea cu terminalul.

---

## Descriere

MiniShell permite executarea comenzilor externe din sistem, suportă pipeline-uri, input interactiv prin `stdin` și include comenzi implementate intern. Arhitectura este modulară, separând logica interpretorului într-o bibliotecă reutilizabilă.

Scopul proiectului este educațional: oferă o implementare clară și controlată a unui interpretor de comenzi folosind API-uri POSIX.

---

## Funcționalități

### Execuție comenzi externe

- Căutare executabile în variabila de mediu `PATH`
- Creare procese folosind `fork()`
- Execuție folosind `execv()`
- Capturare `stdout` și `stderr`
- Suport pentru pipeline-uri prin operatorul `|`
- Determinarea statusului ultimei comenzi

Exemplu:

```bash
ls -l | grep .c | wc -l
```

---


### Comenzi interne

Interpretorul include mai multe comenzi implementate direct în cod, fără a apela procese externe. Acestea gestionează operații precum schimbarea directorului curent, listarea conținutului unui director în format detaliat, afișarea conținutului fișierelor, afișarea informațiilor de utilizare și închiderea aplicației.

Arhitectura permite adăugarea ușoară de noi comenzi interne prin extinderea bibliotecii.

---

## Arhitectură

Structura proiectului:

    .
    ├── main.c
    ├── minishell.h
    ├── minishell.c
    └── README.md

### main.c
- Inițializează `ncurses`
- Gestionează interfața și prompt-ul
- Citește inputul utilizatorului
- Face dispatch către funcțiile din bibliotecă

### minishell.h
- Declară funcțiile publice ale bibliotecii
- Definește interfața dintre UI și logica interpretorului

### minishell.c
- Implementarea execuției comenzilor
- Gestionarea pipeline-urilor
- Implementarea comenzilor interne
- Manipularea proceselor și descriptorilor de fișiere

---

## Tehnologii utilizate

- Limbaj: C
- Bibliotecă TUI: ncurses
- API POSIX:
  - fork
  - execv
  - pipe
  - dup2
  - waitpid
  - open / read / write
  - opendir / readdir / lstat

---

## Compilare

```bash
gcc -Wall -Wextra -O2 main.c minishell.c -lncurses -o minishell
```

---

## Rulare

```bash
./minishell
```

---

## Limitări cunoscute

- Parser simplificat (nu suportă ghilimele sau escaping complex)
- Nu suportă redirecționări (`>`, `<`, `2>`)
- Nu suportă job control (`&`, `fg`, `bg`)
- Comenzile full-screen interactive (`nano`, `top`) nu sunt suportate complet

---

## Posibile îmbunătățiri

- Istoric persistent salvat pe disc
- Autocompletare pentru comenzi
- Suport pentru redirecționări I/O
- Parser avansat cu suport pentru ghilimele
- Job control
- Refactorizare suplimentară pe module (parser separat)

---

## Scop educațional

Acest proiect demonstrează:
- Crearea și sincronizarea proceselor
- Comunicarea inter-proces prin pipe-uri
- Manipularea descriptorilor de fișiere
- Construirea unei interfețe TUI
- Organizarea codului într-o bibliotecă reutilizabilă

---
