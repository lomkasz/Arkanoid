# Projekt 1 – Arkanoid (C++ / SFML 3.1.0)

Klasyczna gra zręcznościowa typu Arkanoid zaimplementowana obiektowo w C++17 z wykorzystaniem biblioteki graficznej **SFML 3.1.0**. Projekt obejmuje maszynę stanów aplikacji, różowe menu główne, system detekcji kolizji, pauzę, ekran ostatniego wyniku oraz serializację i deserializację stanu rozgrywki do pliku tekstowego.

## Architektura projektu

Kod źródłowy znajduje się w jednym pliku `main.cpp` z deklaracjami wewnątrz klas i definicjami metod poza ich zakresem (`klasa::metoda`), podzielonym logicznie na warstwy:

- **Konfiguracja i typy (`Config`, `GameStateMode`, `BlockData`)** – stałe konfiguracyjne (okno `800x600`, siatka `6x7` klocków, nazwa pliku zapisu), maszyna stanów (`Menu`, `Playing`, `Scores`, `Exiting`) oraz struktura danych bloku.
- **Game** – główny kontroler rozgrywki i punkt wejścia (`main`). Zarządza oknem renderowania, pętlą zdarzeń (`processEvents`), aktualizacją fizyki i punktów (`update`), banerami, ekranem wyników oraz wywołaniem zapisu/odczytu.
- **GameState** – kontener przechowujący migawkę (*snapshot*) stanu gry (pozycja paletki, pozycja i wektor prędkości piłki oraz lista aktywnych `BlockData`). Odpowiada za `saveToFile` i `loadFromFile`.
- **Menu** – obsługa menu głównego (`Nowa gra`, `Wczytaj gre`, `Ostatnie wyniki`, `Wyjscie`) w różowej kolorystyce (`255, 105, 180` oraz `255, 210, 235` dla zaznaczenia) z użyciem `sf::Font` i `sf::Text`.
- **paletka** – reprezentacja paletki gracza wraz z ruchem i ograniczeniem do krawędzi ekranu (`clampToBounds`).
- **pilka** – reprezentacja piłki wraz z odbiciami od ścian, paletki oraz bloków (detekcja kolizji z rozstrzyganiem osi najmniejszego przenikania).
- **Stone** – klasa bloku dziedzicząca po `sf::RectangleShape`, przechowująca punkty życia (`1–3 HP`) i aktualizująca kolor na podstawie tablicy `m_colorLUT`.
- **run.bat** – skrypt automatyzujący kompilację i linkowanie projektu pod Windows (MinGW-w64 UCRT).

## Sterowanie

| Klawisz | Działanie |
| :--- | :--- |
| **Strzałki Góra / Dół** | Nawigacja po menu głównym |
| **Enter** | Zatwierdzenie opcji w menu |
| **Strzałki Lewo / Prawo** lub **A / D** | Ruch paletką podczas gry |
| **P** | Pauza |
| **F5** | Zapis aktualnego stanu gry do pliku `zapis.txt` |
| **Esc** | Powrót do menu głównego (lub z ekranu wyników) |

## Format pliku zapisu (`zapis.txt`)

Stan gry zapisywany jest w czytelnym formacie tekstowym:

```text
PADDLE <x> <y>
BALL <x> <y> <vx> <vy>
BLOCKS_COUNT <liczba_aktywnych_blokow>
<blok_1_x> <blok_1_y> <blok_1_hp>
...