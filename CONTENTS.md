# DuckDB Custom ODBC Driver Project

## Contents

| File | Description |
|------|-------------|
| SPEC.md | Full specification - **START HERE** |
| CONTENTS.md | This file |

## Quick Summary

Build a custom Windows DuckDB ODBC driver that automatically runs `ATTACH ... AS export (TYPE postgres)` on every connection, enabling three-part SQL names like `export.scheme.TableName` to work.

## For Claude Code

1. Read SPEC.md first
2. Clone duckdb-odbc repo
3. Figure out how to add a statically-linked extension
4. Create the pg_auto_attach extension per the spec
5. Build for Windows x64
6. The hardest part will be getting the Windows build environment working

## Key Constraint

The SQL queries are hardcoded in an external application and cannot be changed. We can only change the ODBC connection. That's why we need this automatic ATTACH behaviour.
