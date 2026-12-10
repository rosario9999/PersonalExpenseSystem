PRAGMA foreign_keys = ON;
CREATE TABLE IF NOT EXISTS categorie (
id INTEGER PRIMARY KEY AUTOINCREMENT,
nome TEXT NOT NULL UNIQUE
);
CREATE TABLE IF NOT EXISTS spese (
id INTEGER PRIMARY KEY AUTOINCREMENT,
data TEXT NOT NULL CHECK (length(data) = 10),
importo REAL NOT NULL CHECK (importo > 0),
categoria_id INTEGER NOT NULL,
descrizione TEXT,
FOREIGN KEY (categoria_id) REFERENCES categorie(id)
);
CREATE TABLE IF NOT EXISTS budget (
id INTEGER PRIMARY KEY AUTOINCREMENT,
mese TEXT NOT NULL CHECK (length(mese) = 7),
categoria_id INTEGER NOT NULL,
importo REAL NOT NULL CHECK (importo > 0),
UNIQUE (mese, categoria_id),
FOREIGN KEY (categoria_id) REFERENCES categorie(id)
);
INSERT OR IGNORE INTO categorie (nome) VALUES
('Alimentari'),
('Trasporti'),
('Utenze');
INSERT INTO spese (data, importo, categoria_id, descrizione) VALUES
('2025-01-10', 180.50, (SELECT id FROM categorie WHERE nome = 'Alimentari'), 'Spesa supermercato'),
('2025-01-15', 25.00, (SELECT id FROM categorie WHERE nome = 'Alimentari'), 'Pranzo'),
('2025-01-18', 114.50, (SELECT id FROM categorie WHERE nome = 'Alimentari'), 'Mercato'),
('2025-01-20', 120.00, (SELECT id FROM categorie WHERE nome = 'Trasporti'), 'Abbonamento e carburante');
INSERT OR REPLACE INTO budget (mese, categoria_id, importo) VALUES
('2025-01', (SELECT id FROM categorie WHERE nome = 'Alimentari'), 300.00),
('2025-01', (SELECT id FROM categorie WHERE nome = 'Trasporti'), 150.00);
