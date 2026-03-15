# Projektna dokumentacija

## 1) Pregled sistema

Ovaj projekat implementira mini komandni interpreter sa sledećim nivoima:

1. **UI petlja i unos linije** (prompt + limit 512 znakova): [main.cpp](main.cpp#L7-L41)
2. **Leksička analiza** (tokenizacija, navodnici, specijalni tokeni): [LexicAnalysis.cpp](LexicAnalysis.cpp#L28-L109)
3. **Orkestracija izvršavanja** (validacija komande, pipe, redirekcije): [Executor.cpp](Executor.cpp#L358-L479)
4. **Komande** (parsiranje argumenata i poslovna logika): [Commands.cpp](Commands.cpp#L151-L634)
5. **Apstrakcije tokova**:
   - ulaz: [InputStream.h](InputStream.h)
   - izlaz: [OutputSink.h](OutputSink.h)
   - tok greške: [ErrorSink.h](ErrorSink.h)

---

## 2) Klase i odgovornosti

### 2.1 Glavni tok

- **`main`** — [main.cpp](main.cpp#L7-L41)
  - održava prompt petlju,
  - ograničava dužinu linije na 512 karaktera,
  - prosleđuje svaku liniju leksičkoj analizi.

### 2.2 Leksička analiza

- **`LexicAnalysis`** — [LexicAnalysis.h](LexicAnalysis.h), [LexicAnalysis.cpp](LexicAnalysis.cpp)

  - `tokenize`: pravi tokene `Word`, `Quoted`, `Pipe`, `RedirectIn`, `RedirectOut`, `RedirectAppend`.
  - `parseLine`: tokenizuje i delegira u `Executor`.
  - `printLexError`: prikaz greške sa pozicijom i markerom `^`.

- **`Token`, `LexResult`** — [Token.h](Token.h)
  - nose rezultat leksičke analize sa pozicijama tokena (`start`, `end`).

### 2.3 Izvršavanje i planiranje komandi

- **`Executor` (singleton)** — [Executor.h](Executor.h), [Executor.cpp](Executor.cpp)

  - proverava nedozvoljene znakove,
  - mapira naziv komande na `CommandType`,
  - deli liniju na segmente cevi (`|`),
  - obrađuje redirekcije `<`, `>`, `>>`,
  - izvršava komande po segmentima i povezuje tokove.

- Interni pomoćni tipovi u `Executor.cpp`:
  - `SegmentPlan` — plan jedne komande + redirekcije,
  - `CommandSemantics` — semantička pravila po komandi (ima ulaz/izlaz, ima li argument ulaza).

### 2.4 Apstrakcija ulaza

- **`InputStream`** — [InputStream.h](InputStream.h#L16-L23)

  - `hasMore()`, `getChar(char&)`, `readAll(...)`,
  - opcioni `underlyingIStream()` (koristan za rekurzivni `batch`).

- **`ConsoleInput`** — [InputStream.cpp](InputStream.cpp#L4-L53)

  - čita sa konzole,
  - podržava pravi EOF i reset stream stanja nakon EOF.

- **`FileInput`** — [InputStream.cpp](InputStream.cpp#L55-L105)

  - čita sadržaj iz fajla.

- **`StringInput`** — [InputStream.cpp](InputStream.cpp#L107-L135)

  - čita sadržaj iz memorijskog stringa.

- **`createInputStream` factory** — [InputStream.cpp](InputStream.cpp#L137-L147)

### 2.5 Apstrakcija izlaza

- **`OutputSink`** — [OutputSink.h](OutputSink.h#L8-L13)
- **`ConsoleOutput`** — [OutputSink.h](OutputSink.h#L16-L23)
- **`FileOutput`** — [OutputSink.h](OutputSink.h#L25-L33), [OutputSink.cpp](OutputSink.cpp#L9-L24)

### 2.6 Apstrakcija toka greške

- **`ErrorSink`** — [ErrorSink.h](ErrorSink.h#L8-L13)
- **`ConsoleError`** — [ErrorSink.h](ErrorSink.h#L16-L23)
- **`FileError`** — [ErrorSink.h](ErrorSink.h#L25-L33), [ErrorSink.cpp](ErrorSink.cpp#L9-L24)

### 2.7 Prompt stanje

- **`PromptState` (singleton)** — [PromptState.h](PromptState.h), [PromptState.cpp](PromptState.cpp)
  - drži trenutni prompt,
  - podrazumevani prompt je `$`,
  - `prompt` komanda menja vrednost.

### 2.8 Komandni model

- **`Command` (apstraktna)** — [Command.h](Command.h), [Command.cpp](Command.cpp)

  - zajednički kontekst (`CommandExecutionContext`),
  - zajedničko izvlačenje argumenata (`extractArguments`),
  - standardizovan ispis greške (`printError`).

- **`createCommand` factory** — [Commands.cpp](Commands.cpp#L621-L634)

### 2.9 Izvedene komande

Sve su u [Commands.cpp](Commands.cpp):

- `EchoCommand` — [Commands.cpp](Commands.cpp#L151-L189)
- `PromptCommand` — [Commands.cpp](Commands.cpp#L191-L218)
- `TimeCommand` — [Commands.cpp](Commands.cpp#L220-L250)
- `DateCommand` — [Commands.cpp](Commands.cpp#L252-L282)
- `TouchCommand` — [Commands.cpp](Commands.cpp#L284-L315)
- `TruncateCommand` — [Commands.cpp](Commands.cpp#L317-L348)
- `RmCommand` — [Commands.cpp](Commands.cpp#L350-L382)
- `WcCommand` — [Commands.cpp](Commands.cpp#L384-L437)
- `TrCommand` — [Commands.cpp](Commands.cpp#L439-L522)
- `HeadCommand` — [Commands.cpp](Commands.cpp#L524-L580)
- `BatchCommand` — [Commands.cpp](Commands.cpp#L582-L619)

---

## 3) Ključne funkcionalnosti po komandama

- **`echo [argument]`**: prosleđuje ulaz na izlaz bez izmene.
- **`prompt "arg"`**: menja prompt string.
- **`time` / `date`**: ispis vremena/datuma.
- **`touch file`**: pravi prazan fajl, greška ako postoji.
- **`truncate file`**: briše sadržaj postojećeg fajla.
- **`rm file`**: briše postojeći fajl.
- **`wc -w|-c [argument]`**:
  - `-w` broji reči,
  - `-c` broji znakove bez `\n` i `\r`.
- **`tr [arg] -"what" ["with"]`**: zamena/uklanjanje podnizova.
- **`head -ncount [arg]`**: uzima prvih `n` linija.
- **`batch file`**: čita i izvršava linije komandi iz fajla.

---

## 4) Važne linije i zašto postoje

- **Limit dužine komandne linije**: [main.cpp](main.cpp#L8-L9)
  - garantuje zahtev iz zadatka (512).
- **Prompt novi red osim prvog**: [main.cpp](main.cpp#L10-L18)
  - stabilan format prikaza terminala.
- **Ignorisanje ostatka predugačke linije**: [main.cpp](main.cpp#L34-L36)
  - čisti preostali ulaz do kraja reda.
- **Quoted tokenizacija**: [LexicAnalysis.cpp](LexicAnalysis.cpp#L61-L89)
  - čuva sadržaj navodnika kao celinu.
- **Greška sa pozicijom**: [LexicAnalysis.cpp](LexicAnalysis.cpp#L11-L24)
  - pomaže korisniku da locira problem.
- **Validacija dozvoljenih znakova van navodnika**: [Executor.cpp](Executor.cpp#L17-L59)
- **Podela na pipe segmente**: [Executor.cpp](Executor.cpp#L280-L306)
- **Plan redirekcija po segmentu**: [Executor.cpp](Executor.cpp#L308-L354)
- **Semantička pravila po komandi**: [Executor.cpp](Executor.cpp#L143-L195)
- **Mapiranje ulaza (console/file/string)**: [Commands.cpp](Commands.cpp#L72-L87)
- **`wc -c` bez novog reda**: [Commands.cpp](Commands.cpp#L50-L63)

---

## 5) UML dijagrami

### 5.1 Class diagram (visoki nivo)

```mermaid
classDiagram
    class LexicAnalysis {
      +tokenize(line) LexResult
      +parseLine(line)
      +parseLine(line,input,output,error)
    }

    class Executor {
      +getInstance() Executor&
      +execute(tokens,line,input,output,error)
    }

    class Token
    class LexResult

    class Command {
      <<abstract>>
      +execute()*
      #extractArguments(...)
      #printError(...)
    }

    class CommandExecutionContext
    class EchoCommand
    class PromptCommand
    class TimeCommand
    class DateCommand
    class TouchCommand
    class TruncateCommand
    class RmCommand
    class WcCommand
    class TrCommand
    class HeadCommand
    class BatchCommand

    class InputStream {
      <<abstract>>
      +hasMore()*
      +getChar(ch)*
      +readAll(...)*
      +underlyingIStream()
    }
    class ConsoleInput
    class FileInput
    class StringInput

    class OutputSink {
      <<abstract>>
      +stream()*
      +isValid()
      +errorMessage()
    }
    class ConsoleOutput
    class FileOutput

    class ErrorSink {
      <<abstract>>
      +stream()*
      +isValid()
      +errorMessage()
    }
    class ConsoleError
    class FileError

    class PromptState {
      +getInstance()
      +getPrompt()
      +setPrompt(...)
    }

    LexicAnalysis --> Executor
    LexicAnalysis --> LexResult
    LexResult --> Token

    Executor --> Command
    Command --> CommandExecutionContext

    CommandExecutionContext --> InputStream
    CommandExecutionContext --> OutputSink
    CommandExecutionContext --> ErrorSink

    Command <|-- EchoCommand
    Command <|-- PromptCommand
    Command <|-- TimeCommand
    Command <|-- DateCommand
    Command <|-- TouchCommand
    Command <|-- TruncateCommand
    Command <|-- RmCommand
    Command <|-- WcCommand
    Command <|-- TrCommand
    Command <|-- HeadCommand
    Command <|-- BatchCommand

    InputStream <|-- ConsoleInput
    InputStream <|-- FileInput
    InputStream <|-- StringInput

    OutputSink <|-- ConsoleOutput
    OutputSink <|-- FileOutput

    ErrorSink <|-- ConsoleError
    ErrorSink <|-- FileError
```

### 5.2 Sequence diagram (unos jedne komandne linije)

```mermaid
sequenceDiagram
    participant U as User
    participant M as main
    participant L as LexicAnalysis
    participant E as Executor
    participant C as Command

    U->>M: unosi liniju
    M->>L: parseLine(line)
    L->>L: tokenize(line)
    alt lex greska
      L-->>U: Error + pozicija
    else OK
      L->>E: execute(tokens,...)
      E->>E: validacija + pipe/redirekcije
      E->>C: createCommand + execute
      C-->>U: output/error
    end
```

### 5.3 Activity diagram (Executor)

```mermaid
flowchart TD
    A[Tokeni ulaza] --> B{Dozvoljeni znakovi?}
    B -- Ne --> X[Error + pozicija]
    B -- Da --> C[Split po pipe]
    C --> D[Plan segmenta + redirekcije]
    D --> E{Semantika komande OK?}
    E -- Ne --> X
    E -- Da --> F[Priprema input/output sinkova]
    F --> G[Dispatch komande]
    G --> H{Ima jos segmenata?}
    H -- Da --> D
    H -- Ne --> I[Kraj]
```

---

## 6) Ekstenzija sistema

Za dodavanje nove komande:

1. Dodati vrednost u `CommandType`: [Command.h](Command.h#L11-L22)
2. Napraviti izvedenu `*Command` klasu u [Commands.cpp](Commands.cpp)
3. Dodati granu u factory `createCommand`: [Commands.cpp](Commands.cpp#L621-L634)
4. Dodati mapiranje naziva komande u `Executor`: [Executor.cpp](Executor.cpp#L75-L89)
5. Dodati semantiku (ulaz/izlaz/argument): [Executor.cpp](Executor.cpp#L143-L195)

---

## 7) Poznate tehničke napomene

- Lexer i Executor rade validaciju u dve faze: tokenizacija + semantika.
- `batch` koristi isti parser kao i interaktivni mod, pa je ponašanje konzistentno.
- `OutputSink` i `ErrorSink` već imaju i konzolne i fajl implementacije; `FileError` je spreman, ali trenutno nije aktivno vezan za redirekciju tipa `2>`.

---

## 8) Build konfiguracija

- CMake target i svi fajlovi: [CMakeLists.txt](CMakeLists.txt#L1-L21)
