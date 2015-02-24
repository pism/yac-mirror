package de.mpg.mpimet.yacgui.ui;

import java.awt.BorderLayout;

import javax.swing.BorderFactory;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.SwingConstants;

public class MenuPanel extends JPanel {

	private static final long serialVersionUID = 8475751505006519027L;
	
	private static final String HINT_EMPTY = "New Coupling";
	
	private JLabel hint;

	public MenuPanel() {
		createLayout();
	}
	
	private void createLayout() {
		setLayout(new BorderLayout());
		setBorder(BorderFactory.createEtchedBorder());
		
		//The fuctionality to choose components (supposed to be used with 3 and more comp.)
		
//		ImageIcon leftButtonIcon = Helper.createImageIcon(
//				"/img/settings.png");
//		JButton settingsButton = new JButton(leftButtonIcon);
//		settingsButton.addActionListener(new ActionListener() {
//		    @SuppressWarnings("unused")
//			public void actionPerformed(ActionEvent e) {
//		        new CoupleSelectionGui();
//		    }
//		});
//		add(settingsButton, BorderLayout.LINE_START);
		
		hint = new JLabel(HINT_EMPTY);
		hint.setHorizontalAlignment(SwingConstants.CENTER);
		add(hint, BorderLayout.CENTER);
	}
	
	public void setHint(String title) {
		hint.setText(title);
	}
	
}
