# Stalker Forgiveness — контекст проекта

Мод на **S.T.A.L.K.E.R.: Shadow of Chernobyl** на движке **OGSR (OGSR-Engine)**.

## Ключевые директории

1. **Директория с игрой** (запуск и проверка игры; здесь НЕ работаем, для ИИ не нужна):
   `C:\Games\S.T.A.L.K.E.R. Shadow of Chernobyl`

2. **Базовые (немодифицированные) пакеты gamedata** — разархивированные файлы оригинальной игры.
   Их можно копировать/подставлять в gamedata игры (в этом суть моддинга).
   ⚠️ Здесь НИЧЕГО НЕ МЕНЯТЬ (read-only источник):
   `C:\Users\iliec\Desktop\S.T.A.L.K.E.R. nye mod\to_gamedata`

3. **Код движка** — здесь основная работа (C++ код движка OGSR):
   `C:\Users\iliec\source\repos\stalker\OGSR-Engine`

4. **Изменённые файлы gamedata** — здесь основная работа (модифицированные gamedata-файлы мода):
   `C:\Users\iliec\source\repos\stalker\OGSR-Engine\Game\Resources_SoC_1.0006\gamedata`

5. **Рабочая папка пользователя** — для удобства пользователя, ИИ не нужна:
   `C:\Users\iliec\Desktop\S.T.A.L.K.E.R. nye mod`

## Сборка

- Решение: `C:\Users\iliec\source\repos\stalker\OGSR-Engine\Engine.sln`
- Конфигурации: `Debug|x64` и `Release|x64` (фактически большинство проектов собираются как `Release|x64`).
- Платформенный toolset: MSVC **v143** (VS 2022), либо **v145** при `VisualStudioVersion == 18.0` (VS 2026).
- Общие настройки сборки: `OgsrBuildProps.props` (C++20, x64, LargeAddressAware).
- Выходные бинарники: `C:\Users\iliec\source\repos\stalker\OGSR-Engine\bin_x64`
- Установлено: Visual Studio 2022 (Community) и VS 18 / 2026 (Community).

## Изменённые файлы (текущая работа)

Файлы, которые изменяли/добавляли в мод-папке (полные пути):

- **artefacts.ltx** — свойства артефактов (`power_restore_speed` ×1000; электрам `cost = 1`):
  `C:\Users\iliec\source\repos\stalker\OGSR-Engine\Game\Resources_SoC_1.0006\gamedata\config\misc\artefacts.ltx`

- **trade_trader.ltx** — торговля Сидоровича (электры продаются за 1 руб):
  `C:\Users\iliec\source\repos\stalker\OGSR-Engine\Game\Resources_SoC_1.0006\gamedata\config\misc\trade_trader.ltx`

## Система торговли STALKER (файлы trade_*.ltx)

В секции `[trader]` три ключевых параметра:

- **buy_condition** → ссылка на секцию со списком того, что торговец **ПОКУПАЕТ** у игрока.
  Формат строки: `item = <friend_factor>, <enemy_factor>` (множители цены для «друга»/«врага»).
  Пустое значение (`;NO TRADE`) = торговец НЕ покупает этот предмет.

- **sell_condition** → ссылка на секцию со списком того, что торговец **ПРОДАЁТ** игроку.
  Формат строки: `item = <friend_factor>, <enemy_factor>`.
  Пустое значение (`;NO TRADE`) = торговец НЕ продаёт этот предмет.

- **buy_supplies** → ссылка на секцию с **ЗАПАСОМ** торговца (что у него физически есть в инвентаре).
  Формат строки: `item = <count>, <probability>` (count копий, каждая спавнится с вероятностью probability).

Чтобы торговец ПРОДАВАЛ предмет, нужно:
1. добавить его в `buy_supplies` (запас) — иначе у него его физически нет;
2. разрешить в `sell_condition` (не `;NO TRADE`) — иначе он его не продаёт.

Цена продажи = `cost` (из config предмета) × множитель из sell_condition (friend_factor / enemy_factor).
