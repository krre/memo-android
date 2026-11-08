#include "Migrater.h"
#include "Database.h"
#include <QSqlQuery>

#define MIGRATION(ver) \
    m_migrations.append({ ver, [this] { migration##ver(); } })

Migrater::Migrater(Database* db) : m_db(db) {
    MIGRATION(20240306);
}

void Migrater::run() const {
    int dbVersion = version();
    const int latestVersion = m_migrations.last().version;

    if (dbVersion >= latestVersion) return;

    // Backward compatibility
    if (dbVersion == 1) {
        setVersion(latestVersion);
        return;
    }

    for (const auto& migration: m_migrations) {
        if (migration.version <= dbVersion) continue;

        qInfo() << "Run database migration:" << migration.version;
        migration.fn();
        setVersion(migration.version);
    }
}

int Migrater::version() const {
    if (!m_db->db().tables().contains("meta")) {
        return 0;
    }

    QSqlQuery query = m_db->exec("SELECT version FROM meta");
    return query.first() ? query.value("version").toInt() : 0;
}

void Migrater::setVersion(int version) const {
    m_db->exec("UPDATE meta SET version = :version", { { "version", version } });
}

void Migrater::migration20240306() const {
    m_db->exec(R"(
        CREATE TABLE notes(
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            parent_id INTEGER,
            remote_id INTEGER,
            pos INTEGER,
            depth INTEGER,
            title TEXT,
            note TEXT,
            line INTEGER,
            created_at TIMESTAMP DEFAULT (datetime('now', 'localtime')),
            updated_at TIMESTAMP DEFAULT (datetime('now', 'localtime'))
        );)"
    );

    m_db->exec(R"(
        CREATE TABLE meta(
            version INTEGER,
            selected_id INTEGER,
            remote_database TEXT
        );)"
    );

    m_db->exec("INSERT INTO meta (version, selected_id, remote_database) VALUES (0, 0, '{}');");
}
