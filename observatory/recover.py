"""Rotate one lost device credential from a trusted local container console."""
import sqlite3,sys,re,secrets,hashlib,os
uid=sys.argv[1].upper()
if not re.fullmatch('[A-F0-9]{8}',uid):raise SystemExit("Provide the eight-digit world ID")
with sqlite3.connect(os.getenv('GENESIS_DB','/data/worlds.sqlite')) as con:
    row=con.execute("SELECT body FROM worlds WHERE id=?",(uid,)).fetchone()
    if not row:raise SystemExit("Unknown world")
    print(row[0])
    if input("Type the world ID again to revoke the previous credential: ").strip().upper()!=uid:raise SystemExit("Cancelled")
    key=secrets.token_hex(32)
    con.execute("UPDATE worlds SET owner=? WHERE id=?",(hashlib.sha256(key.encode()).hexdigest(),uid))
print("Enter this private device key once in phone setup:",key)
