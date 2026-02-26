# Tema 3 - Protocoale de Comunicație
**Dieaconu Robert-Cristian | Grupa 324CD**

## Descriere

Client HTTP în C care interacționează cu un server REST pentru gestionarea unei biblioteci de filme și colecții. Clientul suportă două roluri: **admin** și **utilizator**, fiecare cu seturi distincte de operații.

Serverul rulează la adresa `63.32.125.183:8081`.

---

## Compilare și rulare

```bash
make        # compilează executabilul `client`
make run    # compilează și pornește clientul
make clean  # șterge fișierele compilate
```

---

## Structura proiectului

```
.
├── client.c              # Punctul de intrare, bucla principală de comenzi
├── request.c / .h        # Construirea cererilor HTTP (GET, POST, DELETE)
├── helper.c / .h         # Funcții ajutătoare (conexiune TCP, send/receive)
├── buffer.c / .h         # Gestionare buffer de comunicație
├── parson.c / .h         # Parser JSON (bibliotecă externă)
├── admin/
│   ├── admin.c / .h      # Comenzi admin: login, logout
├── user/
│   ├── user.c / .h       # Comenzi utilizator: login, logout, get_access, add/get/delete_user
├── movie/
│   ├── movie.c / .h      # Operații pe filme din bibliotecă
└── collection/
    └── collection.c / .h # Operații pe colecții
```

---

## Comenzi disponibile

### Administrare

| Comandă         | Descriere                              | Autentificare necesară |
|-----------------|----------------------------------------|------------------------|
| `login_admin`   | Autentificare ca administrator         | —                      |
| `logout_admin`  | Delogare administrator                 | Admin logat            |
| `add_user`      | Adaugă un utilizator nou               | Admin logat            |
| `get_users`     | Listează toți utilizatorii             | Admin logat            |
| `delete_user`   | Șterge un utilizator după username     | Admin logat            |

### Utilizator

| Comandă      | Descriere                                      | Autentificare necesară |
|--------------|------------------------------------------------|------------------------|
| `login`      | Autentificare ca utilizator (necesită admin)   | —                      |
| `logout`     | Delogare utilizator                            | User logat             |
| `get_access` | Obține token JWT pentru acces la bibliotecă    | User logat             |

### Filme (necesită token JWT)

| Comandă        | Descriere                          |
|----------------|------------------------------------|
| `get_movies`   | Listează toate filmele             |
| `get_movie`    | Afișează detalii despre un film    |
| `add_movie`    | Adaugă un film nou                 |
| `update_movie` | Actualizează datele unui film      |
| `delete_movie` | Șterge un film                     |

### Colecții (necesită token JWT)

| Comandă                     | Descriere                               |
|-----------------------------|-----------------------------------------|
| `get_collections`           | Listează toate colecțiile               |
| `get_collection`            | Afișează detalii despre o colecție      |
| `add_collection`            | Creează o colecție nouă                 |
| `delete_collection`         | Șterge o colecție                       |
| `add_movie_to_collection`   | Adaugă un film într-o colecție          |
| `delete_movie_from_collection` | Elimină un film dintr-o colecție     |

### General

| Comandă | Descriere              |
|---------|------------------------|
| `exit`  | Închide clientul       |

---

## Flux de autentificare

```
login_admin  →  (cookie admin)
    └── add_user / get_users / delete_user

login        →  (cookie user)
    └── get_access  →  (JWT token Bearer)
        └── get_movies / add_movie / get_collections / ...
```

1. Adminul se autentifică cu `login_admin` → se salvează un cookie de sesiune.
2. Adminul creează utilizatori cu `add_user`.
3. Utilizatorul se loghează cu `login` (furnizând și `admin_username`) → cookie user.
4. Utilizatorul apelează `get_access` → primește un token JWT.
5. Toate operațiile pe filme și colecții folosesc header-ul `Authorization: Bearer <token>`.

---

## Endpoint-uri REST utilizate

| Metodă   | Endpoint                                         | Scop                              |
|----------|--------------------------------------------------|-----------------------------------|
| POST     | `/api/v1/tema/admin/login`                       | Login admin                       |
| GET      | `/api/v1/tema/admin/logout`                      | Logout admin                      |
| POST     | `/api/v1/tema/admin/users`                       | Adăugare utilizator               |
| GET      | `/api/v1/tema/admin/users`                       | Listare utilizatori               |
| DELETE   | `/api/v1/tema/admin/users/{username}`            | Ștergere utilizator               |
| POST     | `/api/v1/tema/user/login`                        | Login utilizator                  |
| GET      | `/api/v1/tema/user/logout`                       | Logout utilizator                 |
| GET      | `/api/v1/tema/library/access`                    | Obținere token JWT                |
| GET      | `/api/v1/tema/library/movies`                    | Listare filme                     |
| GET      | `/api/v1/tema/library/movies/{id}`               | Detalii film                      |
| POST     | `/api/v1/tema/library/movies`                    | Adăugare film                     |
| PUT      | `/api/v1/tema/library/movies/{id}`               | Actualizare film                  |
| DELETE   | `/api/v1/tema/library/movies/{id}`               | Ștergere film                     |
| GET      | `/api/v1/tema/library/collections`               | Listare colecții                  |
| GET      | `/api/v1/tema/library/collections/{id}`          | Detalii colecție                  |
| POST     | `/api/v1/tema/library/collections`               | Adăugare colecție                 |
| DELETE   | `/api/v1/tema/library/collections/{id}`          | Ștergere colecție                 |
| POST     | `/api/v1/tema/library/collections/{id}/movies`   | Adăugare film în colecție         |
| DELETE   | `/api/v1/tema/library/collections/{id}/movies/{movieId}` | Eliminare film din colecție |

---

## Dependențe

- Standard C (C99+)
- Biblioteci POSIX: `sys/socket.h`, `netinet/in.h`, `netdb.h`, `arpa/inet.h`
- [parson](https://github.com/kgabis/parson) — parser JSON inclus în sursă
