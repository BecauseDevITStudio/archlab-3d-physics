<p align="center">
  <img src="assets/spinner.svg" width="44" height="44" alt="Loading ring" align="absmiddle" />
  &nbsp;
  <b>ArchLab 3D — Physics &amp; Structural Test</b>
</p>

3D-конструктор и симулятор нагрузки конструкций на **C++**. Позволяет собирать опоры, балки и блоки, настраивать их координаты, размеры, угол и материал, а затем запускать тест на прочность с цветовой индикацией перегрузки.

<p align="center">
  <img src="assets/demo.gif" width="820" alt="ArchLab 3D Demo" />
</p>

## Скриншоты

| Режим редактора | Тест нагрузки (`TEST RUNNING`) |
| --- | --- |
| ![Редактор ArchLab 3D](assets/editor.png) | ![Тест нагрузки ArchLab 3D](assets/stress-test.png) |

## Что уже умеет
- **Верхняя панель инструментов:** запуск и остановка симуляции (`Start` / `Stop`), сброс (`Reset`), добавление элементов (`+Block`, `+Beam`, `+Pillar`, `+Slab`), режимы `Move`, `Scale`, `Rotate`, привязка к сетке (`Snap 0.50`), копирование (`Copy`) и удаление (`Del`).
- **Дерево сцены (`STRUCTURE TREE`):** быстрый выбор объектов (`Pillar_1`, `Pillar_2`, `Beam_3`, `Block_4`).
- **Инспектор (`INSPECTOR`):** настройка формы (`Shape`), позиции `Position (m)`, размеров `Dimensions (m)`, угла `Angle (deg)`, материала (например, `Steel`), режима фиксации (`Anchored OFF (Gravity)`), а также расчёт массы (`Mass`), предела (`Max`) и текущей нагрузки (`Load`).
- **Индикация нагрузки во время теста:** зелёный (`OK`), оранжевый (`High Load`), красный (`Broken`), а кнопка `Stop` возвращает сцену в исходное состояние.

## Управление

| Действие | Управление |
| --- | --- |
| Вращение камеры (`Orbit Camera`) | Зажать ЛКМ и тянуть |
| Выбор объекта (`Select`) | Клик ЛКМ |
| Сдвиг камеры (`Move Pan`) | Зажать колёсико мыши |
| Приближение (`Zoom`) | Прокрутка колёсика (или `Shift` + колёсико для плавного зума) |

## Сборка (Windows / VS Code)
```bash
g++ src/*.cpp -o archlab3d.exe -lraylib -lopengl32 -lgdi32 -lwinmm
./archlab3d.exe
```
