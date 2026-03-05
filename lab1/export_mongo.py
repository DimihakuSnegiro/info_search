import os
import struct
from pymongo import MongoClient
from bs4 import BeautifulSoup

def mongo_export(html, site):
    soup = BeautifulSoup(html, 'lxml')
    site = site.lower()
    
    title_tag = soup.find('h1')
    if title_tag:
        title_text = title_tag.get_text(separator=" ", strip=True)
    else:
        title_tag = soup.find('title')
        title_full = title_tag.get_text(separator=" ", strip=True) if title_tag else ""
        title_text = title_full.split('|')[0].strip()

    paragraphs = []

    if '3dnews' in site:
        article_body = soup.find('div', itemprop='articleBody')
        if article_body:
            for element in article_body.find_all(['p', 'h2', 'h3']):
                if element.find('a', class_='cl-img') or "Обзор" in element.get_text():
                    continue
                
                text = element.get_text(separator=" ", strip=True)
                if text:
                    paragraphs.append(text)
        
        content = f"{title_text}\n\n" + "\n\n".join(paragraphs)
        return content, title_text

    elif 'overclockers' in site:
        article_body = soup.find('div', class_='material-content')
        if article_body:
            for extra in article_body.find_all(['script', 'style', 'div', 'noindex'], class_=['ad-sticly', 'video-box', 'incut-box']):
                extra.decompose()
            
            for p in article_body.find_all(['p', 'h2']):
                text = p.get_text(separator=" ", strip=True)
                if text:
                    paragraphs.append(text)
        
        content = f"{title_text}\n\n" + "\n\n".join(paragraphs)
        return content, title_text

    else:
        main_text = soup.get_text(separator=" ", strip=True)
        return f"{title_text}\n\n" + main_text, title_text

DB_CONF = {
    "host": "localhost",
    "port": 27018,
    "database": "mydatabase2",
    "username": "admin2",
    "password": "secret2",
    "collection": "documents"
}

def export(html_dir, txt_dir, bin_file):
    client = MongoClient(
        host = DB_CONF["host"],
        port = DB_CONF["port"],
        username = DB_CONF["username"],
        password = DB_CONF["password"]
    )
    db = client[DB_CONF["database"]]
    collection = db[DB_CONF["collection"]]

    os.makedirs(html_dir, exist_ok=True)
    os.makedirs(txt_dir, exist_ok=True)
    os.makedirs(os.path.dirname(bin_file), exist_ok=True)

    total_docs = collection.count_documents({})
    
    counter = 0
    with open(bin_file, "wb") as bf:
        bf.write(struct.pack('I', total_docs))
        
        for doc in collection.find({}, {"raw_html": 1, "source_name": 1, "url": 1}):
            html = doc.get("raw_html")
            site = doc.get("source_name")
            url = doc.get("url")
            
            if not html:
                continue
            counter += 1

            html_path = os.path.join(html_dir, f"{counter}.html")
            with open(html_path, "w", encoding="utf-8") as f:
                f.write(html)
            
            text_content, title_text = mongo_export(html, site)
            txt_path = os.path.join(txt_dir, f"{counter}.txt")
            with open(txt_path, "w", encoding="utf-8") as f:
                f.write(text_content)
            title_bytes = title_text.encode('utf-8')
            url_bytes = url.encode('utf-8')
            bf.write(struct.pack('I', len(title_bytes)))
            bf.write(title_bytes)
            bf.write(struct.pack('I', len(url_bytes)))
            bf.write(url_bytes)

            if counter % 100 == 0:
                print(f"Обработано {counter} из {total_docs} документов")

    print(f"Экспорт завершен. Всего записано: {counter}")

if __name__ == "__main__":
    html_dir = input()
    txt_dir = input()
    bin_file = input()
    export(html_dir, txt_dir, bin_file)