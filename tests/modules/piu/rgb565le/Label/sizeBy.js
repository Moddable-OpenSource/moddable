/*---
description: 
flags: [onlyStrict]
---*/

const style = new Style({ font:"16px Open Sans", color: "black" });

const content = new Label(null, {
	top: 0, height: 50, left: 0, width: 50, style,
	skin: new Skin({ fill: "white" }),
	string: "test"
});

new Application(null, { skin: new Skin({ fill: "black" }), contents: [content] });

screen.checkImage("4510175e0a4b0c13f294d9473ddc8a7f");

content.sizeBy(50, 50);
screen.checkImage("93ef85b352c6f45328395798e53720b6");

content.sizeBy(-25, -25);
screen.checkImage("f62e60d434fe1081acab1380f8310fbe");