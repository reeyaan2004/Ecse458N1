import os
import psycopg

def connect():
    return psycopg.connect(host=os.getenv('DB_HOST','PUTSERVERIP'), port=os.getenv('DB_PORT','5432'), dbname=os.getenv('DB_NAME','wirepas'), user=os.getenv('DB_USER','wirepas'), password=os.getenv('DB_PASSWORD',''), sslmode=os.getenv('DB_SSLMODE','require'), connect_timeout=5)
