# Сборка
Существует два режима сборки:
1) Release
2) Debug

Для сборки в Debug (из директории репозитория)
```bash
mkdir -p ./build && cd ./build && cmake -G "Unix Makefiles" -DCMAKE_BUILD_TYPE="Debug" -S .. -B . && cmake --build .
```

Для сборки в Release (из директории репозитория)
```bash
mkdir -p ./build && cd ./build && cmake -G "Unix Makefiles" -S .. -B . && cmake --build .
```
