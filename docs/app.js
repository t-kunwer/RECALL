const storageKey = "recall-demo-notes";

const defaults = [
  {
    id: 1,
    starred: true,
    title: "Welcome to Recall",
    description: "A lightweight note manager for thoughts, tasks, and ideas. Your notes are saved in this browser.",
    category: "Personal",
    tags: "welcome, getting-started"
  },
  {
    id: 2,
    starred: false,
    title: "Project ideas",
    description: "A minimal markdown editor, a local habit tracker, or a tiny terminal-based reading list.",
    category: "Ideas",
    tags: "projects, side-work"
  },
  {
    id: 3,
    starred: false,
    title: "Weekly review",
    description: "Review progress, clear loose tasks, and choose three meaningful priorities for the week ahead.",
    category: "Work",
    tags: "planning, weekly"
  },
  {
    id: 4,
    starred: true,
    title: "Reading list",
    description: "The Pragmatic Programmer, Designing Data-Intensive Applications, and A Philosophy of Software Design.",
    category: "Learning",
    tags: "books, software"
  }
];

let notes = loadNotes();
let activeView = "all";
let activeCategory = null;

const grid = document.querySelector("#notesGrid");
const searchInput = document.querySelector("#searchInput");
const modalBackdrop = document.querySelector("#modalBackdrop");

function loadNotes() {
  try {
    const saved = localStorage.getItem(storageKey);
    return saved ? JSON.parse(saved) : structuredClone(defaults);
  } catch {
    return structuredClone(defaults);
  }
}

function saveNotes() {
  localStorage.setItem(storageKey, JSON.stringify(notes));
}

function escapeHtml(value) {
  return String(value)
    .replaceAll("&", "&amp;")
    .replaceAll("<", "&lt;")
    .replaceAll(">", "&gt;")
    .replaceAll('"', "&quot;");
}

function filteredNotes() {
  const query = searchInput.value.trim().toLowerCase();
  return notes.filter((note) => {
    if (activeView === "starred" && !note.starred) return false;
    if (activeCategory && note.category.toLowerCase() !== activeCategory.toLowerCase()) return false;
    if (!query) return true;
    return [note.title, note.description, note.category, note.tags]
      .join(" ")
      .toLowerCase()
      .includes(query);
  });
}

function render() {
  const visible = filteredNotes();
  grid.replaceChildren();

  document.querySelector("#allCount").textContent = notes.length;
  document.querySelector("#starredCount").textContent = notes.filter((note) => note.starred).length;
  document.querySelector("#resultCount").textContent = `${visible.length} ${visible.length === 1 ? "note" : "notes"}`;

  if (!visible.length) {
    const empty = document.createElement("div");
    empty.className = "empty-state";
    empty.innerHTML = "<div><strong>No notes found</strong><br><br>Try another view or create a new note.</div>";
    grid.append(empty);
  } else {
    visible.forEach((note) => grid.append(createCard(note)));
  }

  renderCategories();
}

function createCard(note) {
  const card = document.createElement("article");
  card.className = "note-card";
  card.tabIndex = 0;
  card.dataset.id = note.id;

  const tags = note.tags
    .split(",")
    .map((tag) => tag.trim())
    .filter(Boolean)
    .slice(0, 3)
    .map((tag) => `<span class="tag">${escapeHtml(tag)}</span>`)
    .join("");

  card.innerHTML = `
    <div class="card-top">
      <span class="card-category">${escapeHtml(note.category || "General")}</span>
      <button class="star-button ${note.starred ? "starred" : ""}" type="button" aria-label="${note.starred ? "Unstar" : "Star"} note">${note.starred ? "★" : "☆"}</button>
    </div>
    <h3>${escapeHtml(note.title)}</h3>
    <p>${escapeHtml(note.description || "No description")}</p>
    <div class="card-tags">${tags}</div>
  `;

  card.querySelector(".star-button").addEventListener("click", (event) => {
    event.stopPropagation();
    note.starred = !note.starred;
    saveNotes();
    render();
  });

  card.addEventListener("click", () => openModal(note));
  card.addEventListener("keydown", (event) => {
    if (event.key === "Enter") openModal(note);
  });
  return card;
}

function renderCategories() {
  const container = document.querySelector("#categoryList");
  const categories = [...new Set(notes.map((note) => note.category || "General"))].sort();
  container.replaceChildren();
  categories.forEach((category) => {
    const button = document.createElement("button");
    button.className = "category-button";
    button.type = "button";
    button.textContent = category;
    button.addEventListener("click", () => {
      activeCategory = category;
      activeView = "all";
      setActiveView();
      document.querySelector("#viewTitle").textContent = category;
      document.querySelector("#viewLabel").textContent = "Category";
      render();
    });
    container.append(button);
  });
}

function setActiveView() {
  document.querySelectorAll("[data-view]").forEach((button) => {
    button.classList.toggle("active", button.dataset.view === activeView && !activeCategory);
  });
}

function openModal(note = null) {
  document.querySelector("#modalTitle").textContent = note ? "Edit note" : "New note";
  document.querySelector("#noteId").value = note?.id || "";
  document.querySelector("#noteTitle").value = note?.title || "";
  document.querySelector("#noteDescription").value = note?.description || "";
  document.querySelector("#noteCategory").value = note?.category || "";
  document.querySelector("#noteTags").value = note?.tags || "";
  modalBackdrop.hidden = false;
  document.querySelector("#noteTitle").focus();
}

function closeModal() {
  modalBackdrop.hidden = true;
  document.querySelector("#noteForm").reset();
}

document.querySelector("#newNote").addEventListener("click", () => openModal());
document.querySelector("#closeModal").addEventListener("click", closeModal);
document.querySelector("#cancelModal").addEventListener("click", closeModal);
modalBackdrop.addEventListener("click", (event) => {
  if (event.target === modalBackdrop) closeModal();
});

document.querySelector("#noteForm").addEventListener("submit", (event) => {
  event.preventDefault();
  const id = document.querySelector("#noteId").value;
  const title = document.querySelector("#noteTitle").value.trim();
  if (!title) return;

  const values = {
    title,
    description: document.querySelector("#noteDescription").value.trim(),
    category: document.querySelector("#noteCategory").value.trim() || "General",
    tags: document.querySelector("#noteTags").value.trim()
  };

  if (id) {
    const note = notes.find((item) => item.id === Number(id));
    Object.assign(note, values);
  } else {
    const nextId = notes.reduce((highest, note) => Math.max(highest, note.id), 0) + 1;
    notes.unshift({ id: nextId, starred: false, ...values });
  }

  saveNotes();
  closeModal();
  render();
});

document.querySelectorAll("[data-view]").forEach((button) => {
  button.addEventListener("click", () => {
    activeView = button.dataset.view;
    activeCategory = null;
    setActiveView();
    document.querySelector("#viewLabel").textContent = "Workspace";
    document.querySelector("#viewTitle").textContent =
      activeView === "starred" ? "Starred" : "All notes";
    render();
  });
});

searchInput.addEventListener("input", render);

document.querySelector("#themeToggle").addEventListener("click", () => {
  document.documentElement.classList.toggle("dark");
  localStorage.setItem("recall-demo-theme", document.documentElement.classList.contains("dark") ? "dark" : "light");
});

document.addEventListener("keydown", (event) => {
  if ((event.metaKey || event.ctrlKey) && event.key.toLowerCase() === "k") {
    event.preventDefault();
    searchInput.focus();
  }
  if (event.key === "Escape" && !modalBackdrop.hidden) closeModal();
});

if (localStorage.getItem("recall-demo-theme") === "dark") {
  document.documentElement.classList.add("dark");
}

render();
