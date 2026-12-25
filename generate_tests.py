
import os

def generate_dataset(folder, total_files):
    os.makedirs(folder, exist_ok=True)

    for i in range(total_files):
        # Every 5 files share identical content
        group = i // 5
        content = f"This is duplicate content group {group}."

        file_path = os.path.join(folder, f"file_{i}.txt")

        with open(file_path, "w") as f:
            f.write(content)

    print(f"Created {total_files} files in {folder}")

generate_dataset("test_100", 100)
generate_dataset("test_500", 500)
generate_dataset("test_1000", 1000)
