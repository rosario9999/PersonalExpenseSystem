#include <iostream>
#include <string>
#include <iomanip>
#include <limits>
#include "sqlite3.h"

using namespace std;

void pulisciInput() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

bool eseguiSQL(sqlite3* db, const char* sql) {
    char* err = nullptr;
    if (sqlite3_exec(db, sql, nullptr, nullptr, &err) != SQLITE_OK) {
        cerr << "Errore SQL: " << (err ? err : "sconosciuto") << "\n";
        sqlite3_free(err);
        return false;
    }
    return true;
}

void inizializzaDB(sqlite3* db) {
    const char* schema =
        "PRAGMA foreign_keys = ON;"
        "CREATE TABLE IF NOT EXISTS categorie ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  nome TEXT NOT NULL UNIQUE"
        ");"
        "CREATE TABLE IF NOT EXISTS spese ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  data TEXT NOT NULL CHECK (length(data) = 10),"
        "  importo REAL NOT NULL CHECK (importo > 0),"
        "  categoria_id INTEGER NOT NULL,"
        "  descrizione TEXT,"
        "  FOREIGN KEY (categoria_id) REFERENCES categorie(id)"
        ");"
        "CREATE TABLE IF NOT EXISTS budget ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  mese TEXT NOT NULL CHECK (length(mese) = 7),"
        "  categoria_id INTEGER NOT NULL,"
        "  importo REAL NOT NULL CHECK (importo > 0),"
        "  UNIQUE (mese, categoria_id),"
        "  FOREIGN KEY (categoria_id) REFERENCES categorie(id)"
        ");";
    eseguiSQL(db, schema);
}

int trovaCategoriaId(sqlite3* db, const string& nome) {
    const char* sql = "SELECT id FROM categorie WHERE nome = ?;";
    sqlite3_stmt* stmt = nullptr;
    int id = -1;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, nome.c_str(), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            id = sqlite3_column_int(stmt, 0);
        }
    }
    sqlite3_finalize(stmt);
    return id;
}

void moduloCategorie(sqlite3* db) {
    pulisciInput();
    string nome;
    cout << "Nome categoria: ";
    getline(cin, nome);

    if (nome.empty()) {
        cout << "Errore: il nome non puo' essere vuoto.\n";
        return;
    }

    if (trovaCategoriaId(db, nome) != -1) {
        cout << "La categoria esiste gia'.\n";
        return;
    }

    const char* sql = "INSERT INTO categorie (nome) VALUES (?);";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, nome.c_str(), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(stmt) == SQLITE_DONE) {
            cout << "Categoria inserita correttamente.\n";
        } else {
            cout << "Errore inserimento categoria.\n";
        }
    }
    sqlite3_finalize(stmt);
}

void moduloInserisciSpesa(sqlite3* db) {
    string data, categoria, descrizione;
    double importo = 0.0;

    cout << "Data (YYYY-MM-DD): ";
    cin >> data;

    cout << "Importo: ";
    if (!(cin >> importo)) {
        pulisciInput();
        cout << "Errore: l'importo deve essere maggiore di zero.\n";
        return;
    }

    pulisciInput();
    cout << "Nome della categoria: ";
    getline(cin, categoria);

    cout << "Descrizione (facoltativa): ";
    getline(cin, descrizione);

    if (importo <= 0) {
        cout << "Errore: l'importo deve essere maggiore di zero.\n";
        return;
    }

    int catId = trovaCategoriaId(db, categoria);
    if (catId == -1) {
        cout << "Errore: la categoria non esiste.\n";
        return;
    }

    const char* sql =
        "INSERT INTO spese (data, importo, categoria_id, descrizione) "
        "VALUES (?, ?, ?, ?);";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, data.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_double(stmt, 2, importo);
        sqlite3_bind_int(stmt, 3, catId);
        sqlite3_bind_text(stmt, 4, descrizione.c_str(), -1, SQLITE_TRANSIENT);

        if (sqlite3_step(stmt) == SQLITE_DONE) {
            cout << "Spesa inserita correttamente.\n";
        } else {
            cout << "Errore nel salvataggio della spesa (controlla formato data).\n";
        }
    }
    sqlite3_finalize(stmt);
}

void moduloBudgetMensile(sqlite3* db) {
    string mese, categoria;
    double importo = 0.0;

    cout << "Mese (YYYY-MM): ";
    cin >> mese;

    pulisciInput();
    cout << "Nome della categoria: ";
    getline(cin, categoria);

    cout << "Importo del budget: ";
    if (!(cin >> importo) || importo <= 0) {
        pulisciInput();
        cout << "Errore: il budget deve essere maggiore di zero.\n";
        return;
    }

    int catId = trovaCategoriaId(db, categoria);
    if (catId == -1) {
        cout << "Errore: la categoria non esiste.\n";
        return;
    }

    const char* sql =
        "INSERT INTO budget (mese, categoria_id, importo) VALUES (?, ?, ?) "
        "ON CONFLICT(mese, categoria_id) DO UPDATE SET importo = excluded.importo;";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, mese.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 2, catId);
        sqlite3_bind_double(stmt, 3, importo);

        if (sqlite3_step(stmt) == SQLITE_DONE) {
            cout << "Budget mensile salvato correttamente.\n";
        } else {
            cout << "Errore nel salvataggio del budget (controlla formato mese).\n";
        }
    }
    sqlite3_finalize(stmt);
}

void reportTotalePerCategoria(sqlite3* db) {
    const char* sql =
        "SELECT c.nome, COALESCE(SUM(s.importo), 0) AS totale "
        "FROM categorie c "
        "LEFT JOIN spese s ON s.categoria_id = c.id "
        "GROUP BY c.id, c.nome "
        "ORDER BY totale DESC;";
    sqlite3_stmt* stmt = nullptr;

    cout << "\n" << left << setw(20) << "Categoria" << right << setw(12) << "Totale Speso" << "\n";
    cout << "--------------------------------\n";
    cout << fixed << setprecision(2);

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            const char* cat = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            double tot = sqlite3_column_double(stmt, 1);
            cout << left << setw(20) << (cat ? cat : "") << right << setw(12) << tot << "\n";
        }
    }
    sqlite3_finalize(stmt);
}

void reportSpeseVsBudget(sqlite3* db) {
    const char* sql =
        "SELECT b.mese, c.nome, b.importo, COALESCE(SUM(s.importo), 0) AS speso "
        "FROM budget b "
        "JOIN categorie c ON c.id = b.categoria_id "
        "LEFT JOIN spese s ON s.categoria_id = b.categoria_id "
        "  AND substr(s.data, 1, 7) = b.mese "
        "GROUP BY b.id, b.mese, c.nome, b.importo "
        "ORDER BY b.mese, c.nome;";
    sqlite3_stmt* stmt = nullptr;

    cout << fixed << setprecision(2);
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            const char* mese = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            const char* cat  = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            double budget = sqlite3_column_double(stmt, 2);
            double speso  = sqlite3_column_double(stmt, 3);

            cout << "\nMese: " << (mese ? mese : "") << "\n";
            cout << "Categoria: " << (cat ? cat : "") << "\n";
            cout << "Budget: " << budget << "\n";
            cout << "Speso: " << speso << "\n";

            if (speso > budget) {
                cout << "Stato: SUPERAMENTO BUDGET\n";
            } else {
                cout << "Stato: ENTRO IL BUDGET\n";
            }
        }
    }
    sqlite3_finalize(stmt);
}

void reportElencoSpese(sqlite3* db) {
    const char* sql =
        "SELECT s.data, c.nome, s.importo, COALESCE(s.descrizione, '') "
        "FROM spese s "
        "JOIN categorie c ON c.id = s.categoria_id "
        "ORDER BY s.data ASC, s.id ASC;";
    sqlite3_stmt* stmt = nullptr;

    cout << "\n" << left << setw(12) << "Data"
         << setw(16) << "Categoria"
         << right << setw(10) << "Importo" << "  "
         << left << "Descrizione\n";
    cout << "-----------------------------------------------------\n";
    cout << fixed << setprecision(2);

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            const char* data = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            const char* cat  = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            double imp       = sqlite3_column_double(stmt, 2);
            const char* desc = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));

            cout << left << setw(12) << (data ? data : "")
                 << setw(16) << (cat ? cat : "")
                 << right << setw(10) << imp << "  "
                 << left << (desc ? desc : "") << "\n";
        }
    }
    sqlite3_finalize(stmt);
}

void moduloReport(sqlite3* db) {
    int scelta = 0;
    do {
        cout << "\n--- MENU REPORT ---\n";
        cout << "1. Totale spese per categoria\n";
        cout << "2. Spese mensili vs budget\n";
        cout << "3. Elenco completo delle spese ordinate per data\n";
        cout << "4. Ritorna al menu principale\n";
        cout << "Inserisci la tua scelta: ";

        if (!(cin >> scelta)) {
            pulisciInput();
            scelta = -1;
        }

        switch (scelta) {
            case 1: reportTotalePerCategoria(db); break;
            case 2: reportSpeseVsBudget(db); break;
            case 3: reportElencoSpese(db); break;
            case 4: break;
            default: cout << "Scelta non valida. Riprovare.\n"; break;
        }
    } while (scelta != 4);
}

int main() {
    sqlite3* db = nullptr;
    if (sqlite3_open("spese.db", &db) != SQLITE_OK) {
        cerr << "Impossibile aprire il database.\n";
        return 1;
    }

    inizializzaDB(db);
    cout << "Benvenuto nel Sistema di Gestione delle Spese Personali!\n";

    int scelta = 0;
    do {
        cout << "\n-------------------------\n";
        cout << "SISTEMA SPESE PERSONALI\n";
        cout << "-------------------------\n";
        cout << "1. Gestione Categorie\n";
        cout << "2. Inserisci Spesa\n";
        cout << "3. Definisci Budget Mensile\n";
        cout << "4. Visualizza Report\n";
        cout << "5. Esci\n";
        cout << "-------------------------\n";
        cout << "Inserisci la tua scelta: ";

        if (!(cin >> scelta)) {
            pulisciInput();
            scelta = -1;
        }

        switch (scelta) {
            case 1: moduloCategorie(db); break;
            case 2: moduloInserisciSpesa(db); break;
            case 3: moduloBudgetMensile(db); break;
            case 4: moduloReport(db); break;
            case 5: cout << "Uscita dal programma.\n"; break;
            default: cout << "Scelta non valida. Riprovare.\n"; break;
        }
    } while (scelta != 5);

    sqlite3_close(db);
    return 0;
}
