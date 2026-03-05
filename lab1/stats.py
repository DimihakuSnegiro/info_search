import os

def analyze_corpus(html_folder, txt_folder):
    html_sizes = []
    txt_sizes = []
    
    for folder, sizes in [(html_folder, html_sizes), (txt_folder, txt_sizes)]:
        for filename in os.listdir(folder):
            path = os.path.join(folder, filename)
            if os.path.isfile(path):
                sizes.append(os.path.getsize(path))
    
    num_docs = len(os.listdir(html_folder))
    total_html_size = sum(html_sizes)
    total_txt_size = sum(txt_sizes)
    avg_html_size = total_html_size / num_docs
    avg_txt_size = total_txt_size / num_docs
    
    print(f"Количество документов: {num_docs}")
    print(f"Общий размер HTML: {total_html_size} байт")
    print(f"Общий размер чистого текста: {total_txt_size} байт")
    print(f"Средний размер HTML: {avg_html_size:.2f} байт")
    print(f"Средний размер чистого текста: {avg_txt_size:.2f} байт")

if __name__ == "__main__":
    html_dir = input()
    txt_dir = input()
    analyze_corpus(html_dir, txt_dir)