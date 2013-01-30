package gui;

import java.awt.Frame;
import java.awt.event.WindowAdapter;
import java.awt.event.WindowEvent;

import javax.swing.JComboBox;
import javax.swing.JDialog;
import javax.swing.JOptionPane;
import javax.swing.JPanel;
import javax.swing.JTabbedPane;

public class CouplingDialog extends JDialog {

	private static final long serialVersionUID = 4524241296615105726L;
	
	private JOptionPane optionPane;
	private String message;
	
	public CouplingDialog(String title, String message) {
		super();
		this.message = message;
		
		String[] interpolations = {"bas", "hjksd", "dfjk"};
		
		JPanel optionPane1 = new JPanel();
		JOptionPane optionPane2 = new JOptionPane(message);
		JOptionPane optionPane3 = new JOptionPane(message);

		JComboBox<String> petList = new JComboBox<String>(interpolations);
		petList.setSelectedIndex(0);
		optionPane1.add(petList);
		
		setTitle("Coupling " + title);
		
		JTabbedPane tabbedPane = new JTabbedPane();
		tabbedPane.addTab("Interpolation", optionPane1);
		tabbedPane.addTab("Timestep", optionPane2);
		tabbedPane.addTab("More", optionPane3);
		setContentPane(tabbedPane);
		
		// Handle window closing correctly.
//		setDefaultCloseOperation(DO_NOTHING_ON_CLOSE);
//		addWindowListener(new WindowAdapter() {
//			public void windowClosing(WindowEvent we) {
//				/*
//				 * Instead of directly closing the window, we're going to change
//				 * the JOptionPane's value property.
//				 */
//				optionPane.setValue(new Integer(JOptionPane.CLOSED_OPTION));
//			}
//		});
	}

}
