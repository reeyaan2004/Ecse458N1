CREATE TABLE IF NOT EXISTS wirepas_reports (
 id bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
 received_at timestamptz NOT NULL DEFAULT clock_timestamp(),
 node_address bigint NOT NULL,
 topic text NOT NULL,
 report_id bigint NOT NULL,
 rx_offset integer NOT NULL,
 payload jsonb NOT NULL
);
CREATE INDEX IF NOT EXISTS reports_node_time ON wirepas_reports(node_address, received_at DESC) WHERE rx_offset=0;
CREATE INDEX IF NOT EXISTS reports_time ON wirepas_reports(received_at DESC);
