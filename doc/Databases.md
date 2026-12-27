# Using databases from Dolphin Smalltalk

Dolphin talks to databases through **ODBC**, the standard Windows interface for databases. The same Smalltalk code works with every database; only the connection string differs.

| Database | Tested with this version of Dolphin |
|---|---|
| [Microsoft SQL Server](#microsoft-sql-server) | Yes: LocalDB, ODBC Driver 17 |
| [PostgreSQL](#postgresql) | Yes: PostgreSQL 19, psqlODBC 18 |
| [MySQL](#mysql) | Yes: MySQL 9.7, Connector/ODBC 26.10 |
| [Microsoft Access](#microsoft-access) | Yes: 64-bit Access Database Engine |
| [MariaDB](#mariadb) | Not recently |
| [Oracle](#oracle) | Not recently |
| [Mimer SQL](#mimer-sql) | Not recently |

Other databases with a 64-bit ODBC driver should work too, but there are no tests for them.

## What you need

1. **A 64-bit ODBC driver** for your database. Dolphin is a 64-bit program, so it can't use 32-bit drivers.
2. **The package `Database Connection`**. It is already in the standard image. In an image without it, evaluate:

   ```smalltalk
   Package manager install: 'Smalltalk\IDE\Database\Database Connection.pax'
   ```

   That package adds the IDE's views of connections and results to `Database Connection Base` (in `Smalltalk\Dolphin\Database\`), which is all that an application needs.

To see which drivers Dolphin can find, evaluate this in a workspace with *Display It*:

```smalltalk
DBConnection installedOdbcDrivers asSortedCollection
```

The connection string must contain the driver's name exactly as it appears in this list. The name often includes a version number, so it can change when you upgrade the driver. (A few entries, such as `ODBC Core`, are not drivers.)

## Connecting

```smalltalk
conn := DBConnection new.
conn connectString: 'DRIVER={PostgreSQL Unicode(x64)};SERVER=localhost;DATABASE=mydb;UID=me;PWD=secret'.
conn connect.

"... use the connection ..."

conn close
```

* `connect` never shows a window, so it suits programs that run unattended. `open` lets the driver ask for anything that is missing, such as a password.
* If a value contains a special character such as `;`, put it in braces: `PWD={my;secret}`.
* `conn dbmsName`, `conn dbmsVersion` and `conn driverVersion` tell you what you are connected to.

You can also set up a data source (DSN) in the Windows program *ODBC Data Sources (64-bit)* and connect by its name:

```smalltalk
conn := DBConnection new.
conn dsn: 'MyDataSource'; uid: 'me'; pwd: 'secret'.
conn connect
```

`DBConnection enumerateDataSources` lists the data sources.

### Keep passwords out of your code

Read them from an environment variable, for example:

```smalltalk
password := SessionManager current getenv: 'MYAPP_DB_PASSWORD'.
conn connectString: ( 'DRIVER={PostgreSQL Unicode(x64)};SERVER=localhost;DATABASE=mydb;UID=me;PWD=<1s>' << password )
```

## Connection strings for each database

Replace the server, database, user and password with your own, and check the driver name against your list of installed drivers.

### Microsoft SQL Server

Driver: *Microsoft ODBC Driver for SQL Server*.

LocalDB on your own computer, with your Windows login:

```
DRIVER={ODBC Driver 17 for SQL Server};SERVER=(localdb)\MSSQLLocalDB;DATABASE=mydb;Trusted_Connection=Yes
```

A server, with a SQL Server login:

```
DRIVER={ODBC Driver 17 for SQL Server};SERVER=myserver\myinstance;DATABASE=mydb;UID=me;PWD=secret
```

Driver 18 and later encrypt the connection by default. A test server without a trusted certificate then needs `TrustServerCertificate=yes` as well.

### PostgreSQL

Driver: *psqlODBC*, the 64-bit version. Use the Unicode driver, not the ANSI one.

```
DRIVER={PostgreSQL Unicode(x64)};SERVER=localhost;PORT=5432;DATABASE=mydb;UID=me;PWD=secret;BoolsAsChar=0;UnknownSizes=2
```

The last two options matter:

* **`UnknownSizes=2`**: without it, the driver cuts off long text. It returns at most 8190 characters of a `text` column, and 255 of a `varchar` column without a length. Dolphin only signals a `DBWarning`, which is easy to miss.
* **`BoolsAsChar=0`**: without it, `boolean` values can arrive as strings instead of `true` and `false`.

PostgreSQL converts names to lower case unless you put them in double quotes. A table created as `"Orders"` must always be written as `"Orders"`.

### MySQL

Driver: *MySQL Connector/ODBC*, the Unicode driver.

```
DRIVER={MySQL ODBC 26.10 Unicode Driver};SERVER=localhost;PORT=3306;DATABASE=mydb;UID=me;PWD=secret;PAD_SPACE=1;COLUMN_SIZE_S32=1
```

* `PAD_SPACE=1` fills `CHAR` values with spaces to their full length, as standard SQL requires.
* `COLUMN_SIZE_S32=1` makes the driver report the size of long columns consistently.
* Use the character set `utf8mb4` for your databases. Even so, the tests found that the driver can't insert characters outside the Basic Multilingual Plane, such as most emoji, as a parameter in a prepared statement.

### Microsoft Access

Driver: *Microsoft Access Database Engine*, the 64-bit version. A 64-bit Microsoft Office may already have installed it.

```
DRIVER={Microsoft Access Driver (*.mdb, *.accdb)};DBQ=C:\Data\mydb.accdb
```

There is no server. `DBQ` is the full path of the database file, which must already exist.

### MariaDB

Driver: *MariaDB Connector/ODBC*. Look up its exact name in the list of installed drivers; it starts with `MariaDB ODBC`.

```
DRIVER={MariaDB ODBC 3.2 Driver};SERVER=localhost;PORT=3306;DATABASE=mydb;UID=me;PWD=secret;CHARSET=utf8mb4
```

If MySQL and MariaDB run on the same computer, they need different ports, so check the port number.

### Oracle

Driver: Oracle's ODBC driver. The tests use a data source named `Oracle`, which holds the server and the user name:

```
DSN=Oracle;PWD=secret
```

### Mimer SQL

```
DRIVER={MIMER};Database=mydb;Uid=me;Pwd=secret
```

## Working with data

The examples use a small table:

```smalltalk
conn exec: 'CREATE TABLE people (id INTEGER, name VARCHAR(50))'
```

### Running a query

```smalltalk
results := conn query: 'SELECT id, name FROM people ORDER BY id'.
results do: [ :row | Transcript print: ( row at: 'id' ); space; display: ( row at: 'name' ); cr ].
results free
```

* `row at: 'name'` finds a column by name, and `row atIndex: 2` by position.
* Use `exec:` for statements that return no rows, such as `INSERT` and `CREATE TABLE`.
* `NULL` becomes `nil`, dates become `Date` and `DateAndTime`, decimals `ScaledDecimal`, and binary data `ByteArray`.
* For a large result that you read once from start to end, `query: aString forwardOnly: true` is faster. It can tie up the connection until you free the results.

### Using parameters

Never build SQL from text that a user typed in: that allows SQL injection. Use a prepared statement, with a `?` for each value:

```smalltalk
insert := conn prepare: 'INSERT INTO people (id, name) VALUES (?, ?)'.
insert paramCols: ( conn columns: 'people' ).
insert values: #( 1 'Ann' ); exec.
insert values: #( 2 'Bob' ); exec.
insert free
```

`paramCols:` tells Dolphin the types of the parameters. It needs one column for each `?`, in the same order. Here, they are simply all the columns of the table. To pass a single value, select its column:

```smalltalk
find := conn prepare: 'SELECT name FROM people WHERE id = ?'.
find paramCols: ( ( conn columns: 'people' ) select: [ :each | each name sameAs: 'id' ] ).
find values: #( 2 ); exec.
names := ( find results collect: [ :row | row at: 'name' ] ) asArray.
find free
```

### Transactions

Normally each statement is saved at once. To save several together, or none of them if something goes wrong:

```smalltalk
conn beginRWTxn.
[ conn exec: 'DELETE FROM people WHERE id = 1'.
conn exec: 'DELETE FROM people WHERE id = 2'.
conn commitTxn ]
	ifCurtailed: [ conn rollbackTxn ]
```

After `commitTxn` or `rollbackTxn`, each statement is saved at once again.

Use `beginRWTxn` ("read/write") if you want to change anything. `beginTxn` starts a read-only transaction: changes made in it are undone, even by `commitTxn`.

### Handling errors

A failed statement signals a `DBError`:

```smalltalk
[ conn exec: 'SELECT * FROM nosuchtable' ]
	on: DBError
	do: [ :ex | Transcript display: ex sqlState; space; display: ex description; cr ]
```

`sqlState` is the standard ODBC error code, and `nativeError` the database's own error number. Less serious messages, including cut-off data, are signalled as a `DBWarning`. Your program continues as if nothing happened, unless you handle it in the same way.

### Looking at the database

```smalltalk
conn tables.                   "The names of the tables"
conn views.                    "The names of the views"
conn columns: 'people'.        "The columns of a table"
conn primaryKeysOf: 'people'   "Its primary key (the Access driver doesn't support this)"
```

## Solving problems

| Problem | What to check |
|---|---|
| "Data source name not found and no default driver specified" | The driver name differs from the one in `DBConnection installedOdbcDrivers`, or only a 32-bit driver is installed. |
| The login fails | Try the same user, password and port in the database's own client program. |
| Text is cut off (PostgreSQL) | Add `UnknownSizes=2` to the connection string. |
| Changes are gone after `commitTxn` | Start the transaction with `beginRWTxn`, not `beginTxn`. |
| "Invalid transaction state" on closing | You turned automatic saving off with `willAutoCommit: false`. End with a transaction, or turn it on again before closing. |
| You want to see what is sent to the driver | `conn traceFile: 'C:\Temp\odbc.log'; isTracing: true`. Turn it off again afterwards: tracing is slow, and the file may contain sensitive data. |

## Running Dolphin's own database tests

The tests are in the package `Smalltalk\Dolphin\Database\Tests\Database Tests.pax`. They need passwords for MySQL, PostgreSQL, Oracle and Mimer SQL: copy `Image\TestSettings.example.cmd` to `Image\TestSettings.cmd` and fill them in. Then start Dolphin with `Start.cmd`, or run all the tests with `TestImage.cmd`. Databases that aren't available are skipped.

**Warning:** the tests create and delete a database called `Northwind`. Don't run them on a server where you have a database of your own with that name.

The test classes are also good examples: see `DBConnectionTest`, and the `connectString` methods of `PostgresNorthwindDB`, `MySqlNorthwindDB` and `SQLServerNorthwindDB`.
