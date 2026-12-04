/*---
description: 
flags: [onlyStrict]
---*/

const style = new Style({ font:"16px Open Sans", color: "black" });

const content = new Text(null, {
	top: 0, height: 50, left: 0, width: 50, style,
	skin: new Skin({ fill: "white" }),
	string: "test"
});

new Application(null, { skin: new Skin({ fill: "black" }), contents: [content] });

screen.checkImage("f5540d10271ed6c15cf51a7b1e0c16ff");

content.sizeBy(50, 50);
screen.checkImage("2b412155da55df24fff83664f6a65994");

content.sizeBy(-25, -25);
screen.checkImage("f1e86ab4b1b2beca792f2efb05736310");