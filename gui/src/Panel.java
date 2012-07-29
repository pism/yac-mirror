import java.awt.Color;
import java.awt.Graphics;

import javax.swing.JPanel;

public class Panel extends JPanel {

	private static final long serialVersionUID = 6236075465182952575L;

	@Override
	public void paint(Graphics graphics) {
		super.paintComponents(graphics);
		this.setBackground(Color.black);
		
		graphics.setColor(Color.BLUE);
		graphics.fillRect(25, 25, 100, 25);
		
		graphics.setColor(Color.RED);
		graphics.drawString("This is our amazing GUI", 25, 75);
		
		// TODO
	}

}
