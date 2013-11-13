package gui.dialog.tabpanel;

import java.awt.BorderLayout;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;

import javax.swing.BoxLayout;
import javax.swing.JComboBox;
import javax.swing.JFormattedTextField;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.JTextField;
import javax.swing.border.EmptyBorder;

import util.Default;
import xml.CouplingOperation;
import xml.Timestep;
import xml.TimestepUnit;

import model.Connection;

import controller.GuiController;

import gui.dialog.collector.Collector;

public class TimestepTabPanel extends TabPanel {

	private static final long serialVersionUID = 1287116936937629062L;

	private static final String TITLE_TIMESTEP = "Timestep";

	private Timestep timestep = Default.TIMESTEP;
	
	private final TimestepUnit timestepUnit;

	public TimestepTabPanel(Collector collector, Connection connection,
			WindowSizeListener listener, String transientStandardName,
			String grid1, String grid2, TimestepUnit timestepUnit) {
		super(collector, connection, listener, transientStandardName, grid1,
				grid2);
		this.timestepUnit = timestepUnit;  
		createLayout();
	}

	@Override
	protected void collect() {
		GuiController.getInstance().setCouplingData(connection, timestep);
	}

	@Override
	protected void createLayout() {
		setLayout(new BorderLayout(5, 5));

		// top: headline
		JPanel top = createHeadlinePanel(TITLE_TIMESTEP);

		// center
		JPanel center = createCenterPanel();
		JPanel timestepOptionsPanel = createTimestepOptionsPanel();
		center.add(timestepOptionsPanel);

		// bottom
		JPanel bottom = createBottomPanel();

		add(top, BorderLayout.PAGE_START);
		add(center, BorderLayout.CENTER);
		add(bottom, BorderLayout.PAGE_END);
	}

	private JPanel createTimestepOptionsPanel() {
		// the panel and its layout
		JPanel optionsPanel = new JPanel();
		optionsPanel
				.setLayout(new BoxLayout(optionsPanel, BoxLayout.PAGE_AXIS));
		
		// timestep unit
		

		// source timestep
		JPanel sourceTimestepPanel = new JPanel();
		JLabel sourceTimestepLabel = new JLabel("Source timestep: ");
		sourceTimestepPanel.add(sourceTimestepLabel);
		final JFormattedTextField sourceTimestepInputField = 
				new JFormattedTextField();
		sourceTimestepInputField.setColumns(10);
		sourceTimestepInputField.setValue(new Integer(timestep.getSource()));
		sourceTimestepInputField.setHorizontalAlignment(JTextField.RIGHT);
		sourceTimestepInputField.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent arg0) {
				timestep.setSource((Integer) sourceTimestepInputField
						.getValue());
			}
		});
		sourceTimestepPanel.add(sourceTimestepInputField);
		JLabel sourceUnitLabel = new JLabel(timestepUnit());
		sourceTimestepPanel.add(sourceUnitLabel);

		// target timestep
		JPanel targetTimestepPanel = new JPanel();
		JLabel targetTimestepLabel = new JLabel("Target timestep: ");
		targetTimestepPanel.add(targetTimestepLabel);
		final JFormattedTextField targetTimestepInputField = 
				new JFormattedTextField();
		targetTimestepInputField.setColumns(10);
		targetTimestepInputField.setValue(new Integer(timestep.getTarget()));
		targetTimestepInputField.setHorizontalAlignment(JTextField.RIGHT);
		targetTimestepInputField.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent arg0) {
				timestep.setTarget((Integer) targetTimestepInputField
						.getValue());
			}
		});
		targetTimestepPanel.add(targetTimestepInputField);
		JLabel targetUnitLabel = new JLabel(timestepUnit());
		targetTimestepPanel.add(targetUnitLabel);

		// coupling period
		JPanel couplingPeriodPanel = new JPanel();
		JLabel couplingPeriodLabel = new JLabel("Coupling period: ");
		couplingPeriodPanel.add(couplingPeriodLabel);
		final JFormattedTextField couplingPeriodInputField = new JFormattedTextField();
		couplingPeriodInputField.setColumns(10);
		couplingPeriodInputField.setValue(new Integer(timestep
				.getCouplingPeriod()));
		couplingPeriodInputField.setHorizontalAlignment(JTextField.RIGHT);
		couplingPeriodInputField.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent arg0) {
				timestep.setCouplingPeriod((Integer) couplingPeriodInputField
						.getValue());
			}
		});
		couplingPeriodPanel.add(couplingPeriodInputField);
		JLabel couplingPeriodUnitLabel = new JLabel(timestepUnit());
		couplingPeriodPanel.add(couplingPeriodUnitLabel);

		// operation
		JPanel operationPanel = new JPanel();
		JLabel operationLabel = new JLabel("Operation: ");
		operationPanel.add(operationLabel);
		final JComboBox<String> operationList = new JComboBox<String>(
				CouplingOperation.toStringArray());
		operationList.setSelectedIndex(0);
		operationList.setBorder(new EmptyBorder(5, 5, 5, 5));
		operationList.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent e) {
				timestep.setCouplingOperation((String) operationList
						.getSelectedItem());
			}
		});
		operationPanel.add(operationList);

		// lag
		JPanel lagPanel = new JPanel();
		JLabel lagLabel = new JLabel("Lag: ");
		lagPanel.add(lagLabel);
		final JFormattedTextField lagInputField = new JFormattedTextField();
		lagInputField.setColumns(10);
		lagInputField.setValue(new Integer(timestep.getLag()));
		lagInputField.setHorizontalAlignment(JTextField.RIGHT);
		lagInputField.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent arg0) {
				timestep.setLag((Integer) lagInputField.getValue());
			}
		});
		lagPanel.add(lagInputField);
		JLabel lagUnitLabel = new JLabel(timestepUnit());
		lagPanel.add(lagUnitLabel);

		optionsPanel.add(sourceTimestepPanel);
		optionsPanel.add(targetTimestepPanel);
		optionsPanel.add(couplingPeriodPanel);
		optionsPanel.add(operationPanel);
		optionsPanel.add(lagPanel);
		return optionsPanel;
	}

	private String timestepUnit() {
		return timestepUnit.toString() + "s";
	}
}
