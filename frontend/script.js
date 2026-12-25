const API_URL = "http://127.0.0.1:8080";

function formatBytes(bytes) {
    if (bytes <= 0) return "0 B";

    const units = ["B", "KB", "MB", "GB", "TB"];
    const index = Math.floor(Math.log(bytes) / Math.log(1024));

    return (bytes / Math.pow(1024, index)).toFixed(2)
        + " " + units[index];
}

function updateStatistics(data) {
    document.getElementById("filesScanned").textContent =
        data.filesScanned;

    document.getElementById("candidateFiles").textContent =
        data.candidateFiles;

    document.getElementById("duplicateGroups").textContent =
        data.duplicateGroupCount;

    document.getElementById("storageSaved").textContent =
        formatBytes(data.recoverableStorage);

    document.getElementById("groupCount").textContent =
        data.duplicateGroupCount + " groups";
}

function displayResults(groups) {
    const container = document.getElementById("resultsContainer");

    container.innerHTML = "";

    if (!groups || groups.length === 0) {
        container.innerHTML = `
            <div class="empty-state">
                <div class="empty-icon">✓</div>
                <h3>No duplicate files found</h3>
                <p>Your scanned folder contains no verified duplicate groups.</p>
            </div>
        `;
        return;
    }

    groups.forEach((group, index) => {
        const groupElement = document.createElement("div");
        groupElement.className = "duplicate-group";

        const header = document.createElement("div");
        header.className = "group-header";

        const heading = document.createElement("h3");
        heading.textContent = "Duplicate Group " + (index + 1);

        const count = document.createElement("span");
        count.textContent = group.files.length + " identical files";

        header.appendChild(heading);
        header.appendChild(count);
        groupElement.appendChild(header);

        // Highlight the file selected by StorageOptimizer.
        if (group.recommendedFile) {
            const recommendation = document.createElement("div");
            recommendation.className = "recommendation-card";

            const recommendationTitle = document.createElement("div");
            recommendationTitle.className = "recommendation-title";
            recommendationTitle.textContent = "✓ Recommended file to preserve";

            const recommendedName = document.createElement("strong");
            recommendedName.className = "recommended-name";
            recommendedName.textContent = group.recommendedFile.name;

            const recommendedPath = document.createElement("small");
            recommendedPath.className = "recommended-path";
            recommendedPath.textContent = group.recommendedFile.path;

            const recommendationNote = document.createElement("p");
            recommendationNote.className = "recommendation-note";
            recommendationNote.textContent =
                "Selected by the existing Storage Optimizer. Other identical copies are potential storage savings.";

            recommendation.appendChild(recommendationTitle);
            recommendation.appendChild(recommendedName);
            recommendation.appendChild(recommendedPath);
            recommendation.appendChild(recommendationNote);
            groupElement.appendChild(recommendation);
        }

        group.files.forEach(file => {
            const row = document.createElement("div");
            row.className = "file-row";

            if (group.recommendedFile &&
                file.path === group.recommendedFile.path) {
                row.classList.add("preserved-file-row");
            }

            const info = document.createElement("div");
            info.className = "file-info";

            const name = document.createElement("strong");
            name.textContent = file.name;

            const path = document.createElement("small");
            path.textContent = file.path;

            info.appendChild(name);
            info.appendChild(path);

            const size = document.createElement("span");
            size.className = "file-size";
            size.textContent = formatBytes(file.size);

            row.appendChild(info);
            row.appendChild(size);

            groupElement.appendChild(row);
        });

        container.appendChild(groupElement);
    });
}

async function startScan() {
    const pathInput = document.getElementById("directoryPath");
    const scanButton = document.getElementById("scanButton");
    const status = document.getElementById("scanStatus");
    const progress = document.getElementById("progressContainer");
    const progressBar = document.getElementById("progressBar");
    const progressText = document.getElementById("progressText");

    const directoryPath = pathInput.value.trim();

    if (!directoryPath) {
        status.textContent = "Please enter a folder path.";
        status.style.color = "#ff8585";
        return;
    }

    scanButton.disabled = true;
    scanButton.textContent = "Scanning...";
    status.textContent = "Connecting to the C++ scanning engine...";
    status.style.color = "#a99cff";

    progress.classList.remove("hidden");
    progressBar.style.width = "20%";
    progressText.textContent = "Scanning files and checking duplicates...";

    try {
        const response = await fetch(API_URL + "/scan", {
            method: "POST",
            headers: {
                "Content-Type": "application/json"
            },
            body: JSON.stringify({
                directoryPath: directoryPath
            })
        });

        progressBar.style.width = "80%";

        const data = await response.json();

        if (!response.ok) {
            throw new Error(data.error || "Scanning failed.");
        }

        updateStatistics(data);
        displayResults(data.groups);

        progressBar.style.width = "100%";
        progressText.textContent = "Scan completed.";

        status.textContent = "Scan completed successfully.";
        status.style.color = "#40c99a";

    } catch (error) {
        status.textContent = "Error: " + error.message;
        status.style.color = "#ff8585";

        progressText.textContent =
            "Could not complete the scan.";
    } finally {
        scanButton.disabled = false;
        scanButton.textContent = "Scan folder";
    }
}
