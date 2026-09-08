#pragma once

#include "Arduino.h"

namespace HTMLTemplates {
static const __FlashStringHelper* MessagePage() {
	return F(R"(<!DOCTYPE html>
<head>
    <meta charset="utf-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <link rel="icon" href="data:,">
</head>
<style>
html {
	color-scheme: light dark;
	font-family: sans-serif;
}
body { 
	display: flex;
    flex-direction: column;
	width: 400px;
	max-width: min(32em, 100vw);
	height: calc(100dvh - 0.55em);
	margin: 0 auto;
	padding: 0;
}
hr {
	margin: 0.5em 0;
}
div.links {
	margin: 0.25em 0;
	width: 100%;
	display: flex;
	flex-wrap: wrap;
	gap: 1em;
}
a {
	margin: 0.25em 0;
}
a:link, a:visited, a:hover, a:active {
    color: LinkText;
}
</style>

<style>
h2 {
    margin-top: auto;
}
h4 {
    margin-bottom: auto;
}
</style>
<title>{TITLE}</title>
<h1>{CAPTION}</h1>
<hr>
<div class="links"><a href='/'>INDEX</a>{LINKS}</div>
<h2>{MESSAGE}</h2>
<h4>{DESCRIPTION}</h4>)");
}
}
