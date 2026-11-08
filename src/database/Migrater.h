#pragma once
#include <QVector>

class Database;

class Migrater {
public:
    Migrater(Database* db);
    void run() const;

private:
    struct Migration {
        int version;
        std::function<void()> fn;
    };

    int version() const;
    void setVersion(int version) const;

    void migration20240306() const;

    Database* m_db = nullptr;
    QVector<Migration> m_migrations;
};
