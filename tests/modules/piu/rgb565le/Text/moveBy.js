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

content.moveBy(50, 50);
screen.checkImage("07a3906064231f295c0ad4750954f445");

content.moveBy(-25, -25);
screen.checkImage("105439eb126c896416d69d0eb7feb87c");