// Tiny HTTP API for the inventory.
import http from "node:http";

const PORT = Number(process.env.PORT ?? 8080);
const items = new Map([
  ["A-100", { name: "Notebook", stock: 42 }],
  ["B-200", { name: "Fountain pen", stock: 3 }],
]);

function send(res, status, body) {
  res.writeHead(status, { "Content-Type": "application/json" });
  res.end(JSON.stringify(body));
}

const server = http.createServer((req, res) => {
  const url = new URL(req.url, `http://${req.headers.host}`);

  if (req.method === "GET" && url.pathname === "/items") {
    return send(res, 200, [...items].map(([sku, item]) => ({ sku, ...item })));
  }

  const match = url.pathname.match(/^\/items\/([A-Z]-\d+)$/);
  if (match && items.has(match[1])) {
    return send(res, 200, items.get(match[1]));
  }

  // TODO: return a proper error document
  send(res, 404, { error: "not found" });
});

server.listen(PORT, () => console.log(`listening on ${PORT}`));
