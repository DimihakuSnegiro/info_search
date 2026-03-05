import sys
import time
import yaml
import logging
import hashlib
import requests
from urllib.parse import urlparse
from bs4 import BeautifulSoup
from pymongo import MongoClient, errors
import threading

class Robot:
    def __init__(self, config_path: str):
        self.config = self.load_config(config_path)
        self.setup_logging()
        self.setup_db()
        self.delay = self.config["logic"]["request_delay"]
        self.recrawl_interval = self.config["logic"]["recrawl_interval"]

    def load_config(self, path):
        try:
            with open(path, "r", encoding="utf-8") as f:
                return yaml.safe_load(f)
        except Exception as e:
            print(f"Ошибка загрузки конфига: {e}")
            sys.exit(1)

    def setup_logging(self):
        logging.basicConfig(
            level=logging.INFO,
            format="%(asctime)s [%(levelname)s] %(message)s",
            handlers=[
                logging.FileHandler("robot.log", encoding="utf-8"),
                logging.StreamHandler()
            ]
        )
        self.logger = logging.getLogger("SearchRobot")

    def setup_db(self):
        db_conf = self.config["db"]
        try:
            self.client = MongoClient(
                host=db_conf["host"],
                port=db_conf["port"],
                username=db_conf.get("username"),
                password=db_conf.get("password"),
                serverSelectionTimeoutMS=5000
            )

            self.db = self.client[db_conf["database"]]
            self.collection = self.db[db_conf["collection"]]
            self.collection.create_index("url", unique=True)
            self.db["crawler_state"].create_index("site_name", unique=True)

        except errors.PyMongoError as e:
            print(f"Ошибка подключения к БД: {e}")
            sys.exit(1)

    def normalize_url(self, url):
        parsed = urlparse(url)
        return f"{parsed.scheme}://{parsed.netloc}{parsed.path}"

    def hash_content(self, html):
        return hashlib.sha256(html.encode("utf-8")).hexdigest()

    def is_allowed_domain(self, url):
        allowed = {"overclockers.ru", "3dnews.ru"}
        try:
            domain = urlparse(url).netloc
            return any(d in domain for d in allowed)
        except Exception:
            return False

    def request_page(self, url, retries=3, backoff=2):
        headers = {"User-Agent": "Mozilla/5.0"}
        for attempt in range(1, retries + 1):
            try:
                response = requests.get(url, headers=headers, timeout=20)
                response.raise_for_status()
                time.sleep(self.delay)
                return response.text
            except requests.RequestException as e:
                self.logger.warning(f"{url} попытка {attempt} не удалась: {e}")
                if attempt < retries:
                    time.sleep(backoff * attempt)
                else:
                    self.logger.error(f"Страница недоступна: {url}")
                    return None

    def get_3dnews_links(self, page_url):
        html = self.request_page(page_url)
        if not html:
            return []

        soup = BeautifulSoup(html, "html.parser")
        links = set()

        for a in soup.find_all("a", class_="entry-header"):
            href = a.get("href")
            if href:
                if href.startswith("/"):
                    href = "https://3dnews.ru" + href
                links.add(href)

        return list(links)

    def get_overclockers_links(self, page_url):
        html = self.request_page(page_url)
        if not html:
            return []

        soup = BeautifulSoup(html, "html.parser")
        links = []
        
        articles = soup.find_all("div", class_="item article-wrap")
        for article in articles:
            a = article.find("a", class_="header")
            if a and a.get("href"):
                links.append("https://overclockers.ru" + a["href"])

        return links

    def process_article(self, url, source_name):
        normalized = self.normalize_url(url)
        now = int(time.time())

        html = self.request_page(url)
        if not html:
            return False

        content_hash = self.hash_content(html)

        try:
            self.collection.insert_one({
                "url": normalized,
                "raw_html": html,
                "source_name": source_name,
                "crawl_date": now,
                "content_hash": content_hash
            })
            return True

        except errors.DuplicateKeyError:
            existing = self.collection.find_one({"url": normalized})
            if not existing:
                return False

            last_crawl = existing.get("crawl_date", 0)
            if now - last_crawl < self.recrawl_interval:
                return False

            if existing.get("content_hash") == content_hash:
                self.collection.update_one(
                    {"url": normalized},
                    {"$set": {"crawl_date": now}}
                )
                return False

            self.collection.update_one(
                {"url": normalized},
                {
                    "$set": {
                        "raw_html": html,
                        "crawl_date": now,
                        "content_hash": content_hash
                    }
                }
            )
            return True

    def crawl_site(self, site):
        name = site["name"]
        base_url = site["base_url"]
        target_articles = site["articles_num"]

        self.logger.info(f"Старт обхода: {name}")
        start_time = time.time()

        state = self.db["crawler_state"].find_one({"site_name": name})
        if not state:
            state = {"site_name": name, "last_page": 1}

        page = state["last_page"]
        saved_count = 0

        while saved_count < target_articles:

            if "3dnews" in base_url:
                page_url = base_url if page == 1 else f"https://3dnews.ru/news/page-{page}.html"
                links = self.get_3dnews_links(page_url)
            else:
                offset = (page - 1) * 20
                page_url = f"https://overclockers.ru/blog?type=news&offset={offset}&max=20"
                links = self.get_overclockers_links(page_url)

            if not links:
                self.logger.warning(f"{name}: страницы закончились")
                break

            self.logger.info(f"{name} страница {page} — {len(links)} ссылок")

            for link in links:
                if saved_count >= target_articles:
                    break

                if not self.is_allowed_domain(link):
                    continue

                if self.process_article(link, name):
                    saved_count += 1
                    self.logger.info(f"{name}: сохранено {saved_count}/{target_articles}")

            self.db["crawler_state"].update_one(
                {"site_name": name},
                {"$set": {"last_page": page}},
                upsert=True
            )

            page += 1

        elapsed = time.time() - start_time
        self.logger.info(
            f"{name}: завершено. Сохранено {saved_count}. "
            f"Время: {elapsed:.2f} сек."
        )

    def run(self):
        threads = []
        try:
            for site in self.config["logic"]["sites"]:
                t = threading.Thread(target=self.crawl_site, args=(site,))
                t.start()
                threads.append(t)

            for t in threads:
                t.join()

        except KeyboardInterrupt:
            self.logger.info("ctrl c")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        print("python robot.py config.yaml")
        sys.exit(1)

    overall_start = time.time()
    robot = Robot(sys.argv[1])
    robot.run()
    overall_elapsed = time.time() - overall_start
    print(f"Общее время работы: {overall_elapsed:.2f} секунд.")