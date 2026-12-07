# Consegna UDP - Reti di Calcolatori (a.a 2026-27)

## Informazioni generali
- Gruppo: G4
- Sistema operativo: Windows
- Ambiente di sviluppo: Eclipse CDT

## Struttura dei progetti
- serverUDP_G4 (`UDP/server.c`): server UDP che resta in ascolto, riceve il messaggio iniziale dal client, risolve e stampa il nomehost del client, invia "OK", riceve stringhe alfanumeriche, converte in MAIUSCOLO ogni vocale presente e rinvia la stringa manipolata al client.
- clientUDP_G4 (`UDP/client.c`): client UDP che legge nomehost e porta del server da tastiera, invia il messaggio iniziale, riceve e stampa "OK", invia stringhe alfanumeriche, stampa le vocali maiuscole ricevute e termina quando viene inserita una stringa vuota.

## Compilazione ed esecuzione
1. Compilare entrambi i sorgenti collegando la libreria ws2_32.
2. Avviare prima il server (`serverUDP_G4`).
3. Avviare il client (`clientUDP_G4`) e inserire da tastiera il nome dell'host e la porta del server.
4. Inserire una stringa alfanumerica alla volta per ricevere le vocali in maiuscolo, fino all'inserimento di una stringa vuota per terminare il client.
