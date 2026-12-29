# How to run the app

```shell
npm run tauri dev
```

Alternatively you can do it as a two stage process. This has the advantage that changes to the Typescript code can be hot reloaded:

```shell
npm run dev
```
Then, in another shell:
```shell
cd src-tauri
cargo run
```
