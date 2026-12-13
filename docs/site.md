# Project website

[English site](https://dertoofficial.github.io/forager-coop-plus/) · [Русский](#русский) · [Deployment](../.github/workflows/pages.yml) · [Browser tests](../tests/site-baseline.cjs)

The static site lives in [site](../site). Update [English](../site/index.html) first, then [Russian](../site/ru/index.html). Keep section IDs identical so the [project guide](../README.md) can link to installation, multiplayer, beta testing and troubleshooting. Use the same public release tag for the download button and its checksum page.

## Local preview

From the project root, stage the images just as Pages does, then serve the directory on the loopback interface.

```powershell
New-Item -ItemType Directory -Force -Path site/assets
Copy-Item assets/screenshots/menu-*.png,assets/branding/cover.png -Destination site/assets
py -3 -m http.server 8080 --bind 127.0.0.1 --directory site
```

Open [English](http://127.0.0.1:8080/) and [Russian](http://127.0.0.1:8080/ru/). Keep the original captures and their version labels together. The 3D island illustrates the project. It is separate from the in-game screenshots.

## Checks and deployment

[Site visual baseline](../.github/workflows/site-baseline.yml) runs Playwright in Chromium, Firefox and WebKit. Review the screenshots and failures in the workflow artifacts. Check keyboard navigation, the screenshot dialog, reduced motion and fallbacks without WebGL or JavaScript. For local runs, set `PLAYWRIGHT_MODULE` to the installed Playwright package and run `node tests/site-baseline.cjs site native/build/site-report`.

[Pages](../.github/workflows/pages.yml) publishes changes to the site and assets on `main`. It copies the images, records the Git revision in `revision.txt` and checks both live pages and their assets. To verify deployment, compare the [published revision](https://dertoofficial.github.io/forager-coop-plus/revision.txt) with the latest commit that changed the site.

## Русский

[Сайт проекта](https://dertoofficial.github.io/forager-coop-plus/ru/) · [Публикация](../.github/workflows/pages.yml) · [Проверки браузеров](../tests/site-baseline.cjs)

Сначала обновите [английскую страницу](../site/index.html), затем [русскую](../site/ru/index.html). Сохраняйте одинаковые идентификаторы разделов. На установку, подключение, бета-тест и решение проблем ведут ссылки из [README](../README.md#русский). Кнопка загрузки и страница с контрольной суммой должны относиться к одному опубликованному релизу.

### Локальный запуск

Выполните команды из корня проекта.

```powershell
New-Item -ItemType Directory -Force -Path site/assets
Copy-Item assets/screenshots/menu-*.png,assets/branding/cover.png -Destination site/assets
py -3 -m http.server 8080 --bind 127.0.0.1 --directory site
```

Откройте [английскую](http://127.0.0.1:8080/) и [русскую](http://127.0.0.1:8080/ru/) страницы. Указывайте версию игры у каждого снимка. Остров в 3D служит отдельной иллюстрацией проекта.

### Проверки и публикация

[Site visual baseline](../.github/workflows/site-baseline.yml) проверяет страницы в Chromium, Firefox и WebKit. Снимки и отчёты доступны в результатах запуска. Проверьте клавиатуру, диалог просмотра, уменьшение движения и работу без WebGL или JavaScript. Для локальной проверки укажите путь к пакету Playwright в `PLAYWRIGHT_MODULE` и запустите `node tests/site-baseline.cjs site native/build/site-report`.

[Pages](../.github/workflows/pages.yml) публикует изменения сайта и графики из `main`. При сборке копируются изображения и записывается версия Git в `revision.txt`. После публикации проверяются обе страницы и их ресурсы. Сравните [версию на сайте](https://dertoofficial.github.io/forager-coop-plus/revision.txt) с последним коммитом, который менял сайт.
