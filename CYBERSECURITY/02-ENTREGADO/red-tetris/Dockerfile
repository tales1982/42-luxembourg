# ---------- deps: install dependencies ----------
FROM node:24-alpine AS deps
WORKDIR /app
COPY package.json package-lock.json ./
RUN npm ci

# ---------- dev: hot reload (source mounted as a volume) ----------
FROM deps AS dev
COPY . .
EXPOSE 3000 5173
CMD ["npx", "concurrently", "-n", "server,client", "-c", "red,blue", "npm:dev:server", "vite --host 0.0.0.0"]

# ---------- build: generate dist/ ----------
FROM deps AS build
COPY . .
RUN npm run build

# ---------- prod: only what is needed to run ----------
FROM node:24-alpine AS prod
ENV NODE_ENV=production PORT=3000 HOST=0.0.0.0
WORKDIR /app
COPY package.json package-lock.json ./
RUN npm ci --omit=dev && npm cache clean --force
COPY src/server ./src/server
COPY src/shared ./src/shared
COPY --from=build /app/dist ./dist
# data/ holds scores.json (high scores); mounted as a volume in docker-compose
RUN mkdir -p data && chown node:node data
USER node
EXPOSE 3000
CMD ["node", "src/server/index.js"]
