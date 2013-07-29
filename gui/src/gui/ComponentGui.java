package gui;

import java.awt.BorderLayout;

import javax.swing.JFrame;
import javax.swing.JPanel;

public class ComponentGui extends JFrame {

	private static final long serialVersionUID = 1311022694660512420L;

	private static final String TITLE = "Components";
	
	public ComponentGui() {
		createAndShowGui();
	}
	
	private void createAndShowGui() {
		
		// init base panel
		JPanel base = new JPanel();
		base.setLayout(new BorderLayout());
		setContentPane(base);
		
		// init window
		setTitle(TITLE);
		setDefaultCloseOperation(JFrame.DISPOSE_ON_CLOSE);
		setSize(700, 480);
		setLocationRelativeTo(null);
		
		// show
		setVisible(true);
	}
}
