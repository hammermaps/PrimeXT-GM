# PrimeXT Documentation
If you want to create a new page or edit an existed, see `docs` subdirectory. All pages located there and structured by language and semantically. 
Pages are written with Markdown, which is pretty simple and convenient language. For convenient working with it, you can use Visual Studio Code. 
Adding or editing documentation pages is straightforward: just read next section "Installation".

After doing everything that described in there: you'll get opened browser window with entire documentation site. 
Also, all of your changes in Markdown pages will be immediately shown in browser. 
If you want to help with documenting PrimeXT, use this instructions and feel free to do pull request!

This website is built using [Docusaurus 3](https://docusaurus.io/), a modern static website generator.

### Installation
First of all, for working with all this stuff you need to install [Node.js](https://nodejs.org/en/download/) (18+, CI uses Node 22.x), if you haven't.
Next, make sure that your working directory is `documentation`, and execute the command below to install all necessary packages:

```
npm ci
```

Then start the local development server and open the shown URL in a browser. Most changes are reflected live without having to restart the server:

```
npm run start
```
