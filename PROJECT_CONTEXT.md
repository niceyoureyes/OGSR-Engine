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
