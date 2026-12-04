/*---
description: 
flags: [onlyStrict]
---*/

const style = new Style({ font:"16px Open Sans", color: ["black", "white"] });
const colorSkin = new Skin({  fill: ["red", "yellow"] });

class StateChangeBehavior {
	changeState(content, state) {
		content.state = state;
	}	
}

const content = new Text(null, {
	height: 50, width: 50, style,
	skin: colorSkin, string: "test", 
	Behavior: StateChangeBehavior
});

new Application(null, {
	skin: new Skin({ fill: "white" }),
	contents: [ content ]
});

screen.checkImage("cbca45a370d984e48cf86de813d286b9");

content.delegate("changeState", 1);
screen.checkImage("c311a21ff8b22748d37fb98d6ae48b98");

content.delegate("changeState", 0.75);
screen.checkImage("3df18da0b1321ae5a205ac20e2bfd862");