package de.mpg.mpimet.yacgui.ui.couple;

import java.awt.BorderLayout;

import javax.swing.JFrame;
import javax.swing.JPanel;

public class CoupleSelectionGui extends JFrame {

	private static final long serialVersionUID = 1311022694660512420L;

	private static final String TITLE = "Components";
	
	private JPanel center;
	
	public CoupleSelectionGui() {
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
		
		// init center panel
		center = new CoupleSelectionPanel(); // TODO
		add(center, BorderLayout.CENTER);
		
		// show
		setVisible(true);
	}
}
