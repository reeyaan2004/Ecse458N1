from flask import Flask, jsonify, request, send_from_directory
from pathlib import Path
from db import connect
from psycopg.rows import dict_row
app = Flask(__name__, static_folder=None)
DIST = Path(__file__).resolve().parent.parent / 'dist'
@app.get('/api/nodes')
def nodes():
    with connect() as conn, conn.cursor(row_factory=dict_row) as cur:
        cur.execute('SELECT DISTINCT node_address FROM wirepas_reports ORDER BY node_address')
        return jsonify([r['node_address'] for r in cur.fetchall()])
@app.get('/api/metrics')
def metrics():
    node = request.args.get('node', type=int)
    hours = request.args.get('hours', 1, type=int)
    if node is None or not 0 <= node <= 4294967295 or hours not in (1,6,24,168):
        return jsonify(error='Invalid node or range'), 400
    with connect() as conn, conn.cursor(row_factory=dict_row) as cur:
        cur.execute('''SELECT received_at, report_id, payload FROM wirepas_reports
          WHERE node_address=%s AND rx_offset=0 AND received_at >= now() - %s * interval '1 hour'
          ORDER BY received_at DESC,id DESC LIMIT 20000''', (node,hours))
        rows=cur.fetchall()[::-1]
        for row in rows: row['received_at']=row['received_at'].isoformat()
        return jsonify(rows)
@app.get('/')
def index(): return send_from_directory(DIST,'index.html')
@app.get('/<path:path>')
def static_files(path): return send_from_directory(DIST,path)
if __name__ == '__main__': app.run(port=5000)
