Programowanie Systemowe Laboratoria 2; Paweł Suchodolski; 279419\.  
W tym laboratorium zajęto się zagadnieniem makefile w systemie Unix. 

# 1\. Iteracja Makefile

Pierwsza wersja polegała na wykonaniu dwóch prostych poleceń ‘echo’ w celu demonstracji działania narzędzia, za pomocą dwóch reguł: ‘all’ i ‘clean’. 

Warto zauważyć że poprawne wykonanie skryptu bez modyfikacji spowoduje również wyświetlenia działań/efektów komend. Można temu zapobiec:

- Dodanie znaku @ przed każdą pojedynczą komendą.   
- Użycie ‘.SILENT’ na początku pliku.  
- Wywołanie polecenia make z parametrem \-s.

# 2\. Iteracja Makefile

Druga wersja to totalna konwersja pierwszej iteracji, zostawiając jedynie nazwy reguł, by reguła ‘all’ tworzyła plik w formacie **Username.Timestamp.txt**, zaś reguła ‘clean’ usuwa wszystkie pliki utworzone przez regułę ‘all’.   
Początkowo, pobieranie nazwy użytkownika jak i aktualnego czasu następowało do pojedynczej zmiennej, co zostało zmienione na rzecz rozbicia na dwie oddzielne zmienne połączone już przy tworzeniu pliku **Username.Timestamp.txt** 

Rozbijanie w taki sposób zwiększa czytelność kodu, zmniejsza ryzyko błędów oraz pozwala na używanie na przykład wartości nazwy użytkownika do innych zastosowań. 

Reguła ‘clean’ czyści poprzez wyszukiwanie plików zaczynających się na nazwę użytkownika, dzięki czemu mamy możliwość usuwania tych plików nawet po upływie timestamp’u. 

# 3\. Iteracja Makefile

Trzecia wersja to modyfikacja wersji drugiej, w której zachodzi głęboka modyfikacja zarówno ‘clean’ i ‘all’. By dokonać symplifikacji czyszczenia, wszystkie pliki wytworzone przez ‘all’ są wytwarzane w nowo utworzonym folderze ‘*Build*’. Na początku w wersji “3.1” samo tworzenie pliku **Username.Timestamp.txt** zostało przeniesione do folderu ‘*Build*’, zaś w wersji “3.2” został dodany nowy plik **data.txt**  zawierający w swojej treści obecny czas. Ostatecznie, zawartość **data.txt** jest kopiowana do **Username.Timestamp.txt**

Reguła clean została uproszczona, sprowadzona do usuwania folderu ‘Build’

Ostatecznie zostały dodane zależności do pliku Makefile

USER\_NAME := \$(shell whoami)  
TIMESTAMP := \$(shell date \+%Y%m%d\_%H%M%S)  
FILENAME := \$(USER\_NAME).\$(TIMESTAMP).txt  
BUILD\_DIR := Build

all: \$(BUILD\_DIR)/\$(FILENAME)

\$(BUILD\_DIR)/\$(FILENAME): \$(BUILD\_DIR)/data.txt  
	cp \$(BUILD\_DIR)/data.txt \$(BUILD\_DIR)/\$(FILENAME)

\$(BUILD\_DIR)/data.txt: | \$(BUILD\_DIR)  
	echo \$(TIMESTAMP) \> \$(BUILD\_DIR)/data.txt

\$(BUILD\_DIR):  
	mkdir \-p \$(BUILD\_DIR)

clean:  
	rm \-rf \$(BUILD\_DIR)