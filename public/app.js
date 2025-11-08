// @ts-check

// @ts-ignore
import { initializeApp } from "https://www.gstatic.com/firebasejs/12.5.0/firebase-app.js";
// @ts-ignore
import { getDatabase, connectDatabaseEmulator, ref, set, onValue } from "https://www.gstatic.com/firebasejs/12.5.0/firebase-database.js"

const firebaseConfig = {
    apiKey: "AIzaSyBeU5FmTkxyF8Qa3K9EiVD53PEDNF9VEVU",
    authDomain: "esp32-lab-4569c.firebaseapp.com",
    databaseURL: "https://esp32-lab-4569c-default-rtdb.asia-southeast1.firebasedatabase.app",
    projectId: "esp32-lab-4569c",
    storageBucket: "esp32-lab-4569c.firebasestorage.app",
    messagingSenderId: "521683919739",
    appId: "1:521683919739:web:efeba827736e2721ec93de",
};

// Initialize Firebase
const app = initializeApp(firebaseConfig);
const db = getDatabase(app);

// Connect to emulator if running locally
if (location.hostname === "localhost" || location.hostname === "127.0.0.1") {
    connectDatabaseEmulator(db, "127.0.0.1", 9000);
}

/**
 * Enrolls a new user in the database
 * 
 * @param {string} uid 
 * @param {string} name 
 * @param {boolean} isAuthorized
 * @param {string} lastModifiedBy
 * @param {string} lastModifiedAt
 */
async function updateUserAccess(uid, name, isAuthorized, lastModifiedBy, lastModifiedAt) {
    try {
        await set(ref(db, `users/${uid}`), {
            name: name,
            isAuthorized: isAuthorized,
            lastModifiedBy: lastModifiedBy,
            lastModifiedAt: lastModifiedAt
        });
        console.log(`updateUserAccess: ${uid} (${name}) access ${isAuthorized ? "granted" : "revoked"} by ${lastModifiedBy}`);
    } catch (err) {
        console.error("updateUserAccess: error", err);
    }
}

document.addEventListener("DOMContentLoaded", () => {
    const grantBtn = /** @type {HTMLInputElement} */ (
        document.getElementById("grantBtn"));
    const revokeBtn = /** @type {HTMLInputElement} */ (
        document.getElementById("revokeBtn"));
    const uidInput = /** @type {HTMLInputElement} */ (
        document.getElementById("uidInput"));
    const nameInput = /** @type {HTMLInputElement} */ (
        document.getElementById("nameInput"));
    const usersTbody = /** @type {HTMLTableSectionElement} */ (
        document.getElementById("usersTbody"));

    /**
     * Handles both grant and revoke actions
     * @param {boolean} isAuthorized
     */
    const handleAccessUpdate = (isAuthorized) => {
        const uid = uidInput.value.trim();
        const name = nameInput.value.trim();
        if (!uid || !name) {
            alert("Please enter both UID and name before proceeding.");
            return;
        }
        updateUserAccess(uid, name, isAuthorized, "admin", new Date().toISOString());
        uidInput.value = "";
        nameInput.value = "";
    };

    grantBtn.addEventListener("click", () => handleAccessUpdate(true));
    revokeBtn.addEventListener("click", () => handleAccessUpdate(false));

    const usersRef = ref(db, "users");

    /**
     * Format ISO timestamp to readable local string in Sri Lanka timezone (Asia/Colombo)
     * Falls back to the raw string if parsing fails.
     * @param {string} iso
     * @returns {string}
     */
    const formatTimestamp = (iso) => {
        if (!iso) return "";
        try {
            const d = new Date(iso);
            if (isNaN(d.getTime())) return iso;
            // Use Intl to show timezone-aware localized string
            return d.toLocaleString(undefined, { timeZone: "Asia/Colombo" });
        } catch {
            return iso;
        }
    };

    /**
     * Render users snapshot to the table body
     * @param {any} snapshot
     */
    const renderUsers = (snapshot) => {
        usersTbody.innerHTML = ""; // clear
        const users = snapshot.val();
        if (!users) {
            // no users
            // const tr = document.createElement("tr");
            // const td = document.createElement("td");
            // td.colSpan = 5;
            // td.textContent = "No users enrolled";
            // tr.appendChild(td);
            // usersTbody.appendChild(tr);
            return;
        }

        // iterate keys (UIDs) in insertion order
        Object.entries(users).forEach(([uid, user]) => {
            const tr = document.createElement("tr");

            const uidTd = document.createElement("td");
            uidTd.textContent = uid;
            tr.appendChild(uidTd);

            const nameTd = document.createElement("td");
            nameTd.textContent = user.name ?? "";
            tr.appendChild(nameTd);

            const authTd = document.createElement("td");
            authTd.textContent = user.isAuthorized ? "true" : "false";
            tr.appendChild(authTd);

            const byTd = document.createElement("td");
            byTd.textContent = user.lastModifiedBy ?? "";
            tr.appendChild(byTd);

            const atTd = document.createElement("td");
            atTd.textContent = formatTimestamp(user.lastModifiedAt ?? "");
            tr.appendChild(atTd);

            usersTbody.appendChild(tr);
        });
    };

    // Attach realtime listener that calls renderUsers whenever users data changes
    onValue(usersRef, (/**@type {any} */ snapshot) => {
        renderUsers(snapshot);
    }, (/**@type {any} */ err) => {
        console.error("Failed to read users:", err);
    });
});
