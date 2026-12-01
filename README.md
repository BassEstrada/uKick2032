# uKick2032 — Low‑Power Kick Generator for STC8G

![uKick2032 Project Banner](banner.png)

Low-power kick-drum machine for STC8G: 4 μA idle, 400 μA peak, CR2032 powered.

## Что внутри

- `uKick.c` — исходный код генератора (фазовый аккумулятор, свип частоты, огибающая).
- `uKick.ihx` — готовая прошивка для STC8G1K17 (SDCC).
- `banner.png` — фото прототипа и осциллограмма удара.

## Как залить прошивку

1. Скачай `uKick.ihx`.
2. Открой STC-ISP (или stc8prog на Linux, выбери чип **STC8G1K17**.
3. Подключи плату по UART (TX↔RX, 3.3 В).
4. Нажми «Download/Program».

## Сборка из исходников

Требуется SDCC:
```bash
sdcc -mmcs51 --model-small uKick2032.c
