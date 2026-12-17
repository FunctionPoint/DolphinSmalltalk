@ECHO OFF
REM User names and passwords for the database tests, read by the scripts that start Dolphin (TestImage.cmd, Probe.cmd and
REM Start.cmd). Copy this file to TestSettings.cmd, which git ignores, and fill it in there.
REM Leave a password empty to skip that database's tests. Keep the quotes, write a % in a password as %%, and don't use
REM ; { } " or spaces in one, as the passwords go into ODBC connection strings and command lines.
REM The tests create and drop a database called Northwind on this machine. Use passwords of throwaway test databases only.

SET "DOLPHIN_TEST_MYSQL_USER=root"
SET "DOLPHIN_TEST_MYSQL_PASSWORD="

SET "DOLPHIN_TEST_POSTGRES_USER=postgres"
SET "DOLPHIN_TEST_POSTGRES_PASSWORD="

SET "DOLPHIN_TEST_ORACLE_USER=system"
SET "DOLPHIN_TEST_ORACLE_PASSWORD="

SET "DOLPHIN_TEST_MIMER_USER=SYSADM"
SET "DOLPHIN_TEST_MIMER_PASSWORD="

REM Used only when the CI environment variable is set; otherwise the tests connect to LocalDB with your Windows login.
SET "DOLPHIN_TEST_SQLSERVER_USER=sa"
SET "DOLPHIN_TEST_SQLSERVER_PASSWORD="
