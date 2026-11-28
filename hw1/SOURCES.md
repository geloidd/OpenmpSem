# Источники и инструменты

## Источники и инструменты
Советы однокурсников, презентация
[документация на сайте microsoft(немного)](https://learn.microsoft.com/ru-ru/cpp/parallel/openmp/d-using-the-schedule-clause?view=msvc-170)
[Решение SuslovED,вариант вариант 13, hw1/src/particles.c](https://github.com/SuslovED/openmp-course/blob/cb26c27d451b79c7cb415e122ea825968a5a916e/hw1/src/particles.c)
[документация на сайте microsoft(немного)](https://learn.microsoft.com/ru-ru/cpp/parallel/openmp/d-using-the-schedule-clause?view=msvc-170)
Материалы курса
Gemini


## Для чего
Gemini - устранение проблемы с неустановленным archer, в стандартной сборке libomp archer'а на мак  нет, поиск информации, метод Ньютона.
Остальное - разобраться как и что делать

## Где источник ошибся
Код одногруппника - описано в review. Коротко: проблема, связанная с ассоциативностью сложения. Аналогичная проблема была и у меня: исправил, добавив функцию поиска полной суммы после заполнения массива на каждой итеарции. Обнаржил с помощью make bench THREADS=1,2,4,8,12,16


## Как проверяли
Опять же, make bench THREADS=1,2,4,8,12,16, make tsan(гонки), make test

## Что сделано самостоятельно
была проблема, связанная с расхождение ошибки при make bench forces_full и tri - не обнулял вектор сил fx fy fz. Обнаружил расхождения результатов на make bench, параллелизация newton.c, particles.c и др.

