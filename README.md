Компиляция и запуск сервера
```
g++ .\receiver.cpp -o receiver.exe -lws2_32 -municode
.\receiver.exe output.txt
```

Компиляция и запуск клиента
```
g++ .\sender.cpp -o sender.exe -lws2_32 -municode -lmswsock
.\sender.exe input.txt
```
