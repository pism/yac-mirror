package gui;

import java.awt.GridBagLayout;
import java.awt.GridLayout;

import javax.swing.BorderFactory;
import javax.swing.JFormattedTextField;
import javax.swing.JLabel;
import javax.swing.JPanel;

public class SettingsPanel extends JPanel {

	private static final long serialVersionUID = -8928464335165056558L;
	
	private static final int HGAP = 10;
	private static final int VGAP = 10;
	private static final String TITLE = "Basic settings";
	private static final String START_DATE = "Start date";
	private static final String END_DATE = "End date";
	private static final String TIMESTEP_UNIT = "Timestep unit";
	private static final String DEFAULT_START = "2008-03-09 16:05:07Z";
	private static final String DEFAULT_END = "2008-03-10 16:05:07Z";
	private static final String DEFAULT_TIMESTEP_UNIT = "nbr_secs";

	public SettingsPanel() {
		createLayout();
	}
	
	private void createLayout() {
		setLayout(new GridLayout(2, 2, HGAP, VGAP));
		setBorder(BorderFactory.createTitledBorder(TITLE));
		
		// start date
		JPanel startDatePanel = new JPanel();
		JLabel startDateLabel = new JLabel(START_DATE);
		startDatePanel.add(startDateLabel);
		JFormattedTextField startDateTextField = new JFormattedTextField();
		startDateTextField.setColumns(20);
		startDateTextField.setText(DEFAULT_START);
		startDatePanel.add(startDateTextField);
		
		// end date
		JPanel endDatePanel = new JPanel();
		JLabel endDateLabel = new JLabel(END_DATE);
		endDatePanel.add(endDateLabel);
		JFormattedTextField endDateTextField = new JFormattedTextField();
		endDateTextField.setColumns(20);
		endDateTextField.setText(DEFAULT_END);
		endDatePanel.add(endDateTextField);
		
		// timestep unit
		JPanel timestepUnitPanel = new JPanel();
		JLabel timestepUnitLabel = new JLabel(TIMESTEP_UNIT);
		timestepUnitPanel.add(timestepUnitLabel);
		JFormattedTextField timestepUnitTextField = new JFormattedTextField();
		timestepUnitTextField.setColumns(7);
		timestepUnitTextField.setText(DEFAULT_TIMESTEP_UNIT);
		timestepUnitPanel.add(timestepUnitTextField);
		
		add(startDatePanel);
		add(endDatePanel);
		add(timestepUnitPanel);
	}

}
